#include "remote_worker.hpp"

#include <boost/bind/bind.hpp>
#include <iostream>

using namespace boost::placeholders;

// using namespace tcp;

namespace rmtwork {

RemoteWorker::RemoteWorker()
        : service_{}
        , thread_{}
        , seconds_timer_{service_}
        , started_{false}
        , port_{0}
        , user_clb_{}
        , listen_socket_{service_}
        , ip_address_{}
        , acceptor_{service_}
        , socket_storage_{} {}

RemoteWorker::~RemoteWorker() {}

std::string RemoteWorker::BuffToStr(uint8_t* buff, size_t sz) {
    std::stringstream ss;
    for (size_t i = 0; i < sz; ++i)
        ss << std::setw(2) << std::hex << (int)buff[i] << " ";
    return std::string(ss.str());
}

bool RemoteWorker::Start(uint16_t tcp_port, UserCallback clb) {
    if (started_) {
        return false;
    }
    port_ = tcp_port;
    user_clb_ = clb;

    started_ = true;
    ScheduleSecondsTimer();  // to keep service alive after run()
    thread_ = std::thread(std::bind(&RemoteWorker::ServiceThread, this));

    return true;
}
bool RemoteWorker::Stop() {
    if (!started_) {
        return false;
    }
    // stop acceptor thread & all opened sockets
    acceptor_.cancel();
    acceptor_.close();
    for (auto& it : socket_storage_) {
        it->cancel();
        it->close();
    }

    seconds_timer_.cancel();
    std::cout << "Start to join service thread..." << std::endl;
    thread_.join();
    std::cout << "Thread joined OK" << std::endl;
    started_ = false;

    return true;
}

void RemoteWorker::SecondsHandler(const boost::system::error_code& error) {
    if (error) {
        return;  // timer was cancelled
    }

    ScheduleSecondsTimer();
}

void RemoteWorker::ScheduleSecondsTimer() {
    seconds_timer_.expires_from_now(std::chrono::seconds{1});
    seconds_timer_.async_wait(boost::bind(&RemoteWorker::SecondsHandler,
                                          shared_from_this(),
                                          boost::asio::placeholders::error));
}

void RemoteWorker::ServiceThread() {
    std::cout << "Service Started..." << std::endl;
    service_.run();
    std::cout << "Service Finished" << std::endl;
}

bool RemoteWorker::IsStarted() { return started_; }

awaitable<void> RemoteWorker::AsyncListen() {
    std::cout << "Start listening port " << port_ << std::endl;
    acceptor_ = tcp_acceptor(service_, {boost::asio::ip::tcp::v4(), port_});
    while (acceptor_.is_open() && IsStarted()) {
        if (auto [e, socket] = co_await acceptor_.async_accept();
            socket.is_open()) {
            if (e) {
                std::cerr << "Error get connection from client " << e.message()
                          << std::endl;
            } else {
                auto cl_ip = socket.remote_endpoint().address().to_string();
                std::cout << "Accepted connection from " << cl_ip << std::endl;
                co_spawn(service_, ClientLoop(std::move(socket)), detached);
            }
        }
    }
    std::cout << "Stop listening port " << port_ << std::endl;
}

awaitable<void> RemoteWorker::ClientLoop(tcp_socket socket) {
    uint8_t rcv_buffer[kMaxFrameSize];
    FrameHeader* header = reinterpret_cast<FrameHeader*>(rcv_buffer);
    boost::asio::steady_timer timer(service_);
    size_t bytes_read = 0;
    uint16_t len = 0;
    bool frame_started = false;

    auto timer_handler =
        [&socket, &bytes_read,
         &len]([[maybe_unused]] const boost::system::error_code& error) {
            std::cout << "Incoming packet: wrong packet length received "
                      << bytes_read << ", expected "
                      << len + sizeof(FrameHeader);

            socket.close();
        };
    socket_storage_.push_back(&socket);
    while (socket.is_open() && IsStarted()) {
        if (!frame_started) {
            bytes_read = 0;
            memset(rcv_buffer, 0, sizeof(rcv_buffer));
        }
        auto [r_error, nread] = co_await socket.async_read_some(
            boost::asio::buffer(&rcv_buffer[bytes_read],
                                kMaxFrameSize - bytes_read));
        if (r_error) {
            if (r_error.value() != 2) {  // 2 - End of file
                                         // (normal situation)
                std::cerr << "Error receive message " << r_error.message()
                          << " (" << r_error.value() << ")" << std::endl;
            }
            break;
        }
        timer.cancel();
        bytes_read += nread;
        if (bytes_read < sizeof(FrameHeader)) {
            // to small header - need read again
            timer.expires_from_now(std::chrono::milliseconds{100});
            timer.async_wait(timer_handler);
            frame_started = true;
            continue;  // goto async_read_some
        }
        len = ntohs(header->data_len);
        std::cout << "Expected len: " << len + sizeof(FrameHeader)
                  << ", reseived " << bytes_read << std::endl;
        if (bytes_read < (len + sizeof(FrameHeader))) {
            // we get only some part of PDU
            timer.expires_from_now(std::chrono::milliseconds{100});
            timer.async_wait(timer_handler);
            frame_started = true;
            continue;  // goto async_read_some
        }
        frame_started = false;
        std::cout << "Bytes read: [" << BuffToStr(rcv_buffer, bytes_read) << "]"
                  << std::endl;
    }

    socket_storage_.remove(&socket);
}

}  // namespace rmtwork