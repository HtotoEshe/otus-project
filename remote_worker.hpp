#pragma once

#include <atomic>
#include <boost/asio.hpp>
#include <boost/asio/as_tuple.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/io_service.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/read_until.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/streambuf.hpp>
#include <boost/asio/write.hpp>
#include <boost/atomic.hpp>
#include <boost/bind/bind.hpp>
#include <boost/enable_shared_from_this.hpp>
#include <boost/shared_ptr.hpp>
#include <cstdint>
#include <functional>
#include <list>
#include <map>
#include <set>
#include <string.h>
#include <thread>
#include <time.h>
#include <vector>

#include "common.hpp"

namespace rmtwork {

using boost::asio::as_tuple_t;
using boost::asio::awaitable;
using boost::asio::use_awaitable_t;
using boost::asio::ip::tcp;
using default_token = as_tuple_t<use_awaitable_t<>>;
using tcp_acceptor =
    default_token::as_default_on_t<boost::asio::ip::tcp::acceptor>;
using tcp_socket = default_token::as_default_on_t<boost::asio::ip::tcp::socket>;
using boost::asio::co_spawn;
using boost::asio::detached;
using boost::asio::use_awaitable;
namespace this_coro = boost::asio::this_coro;

class RemoteWorker : public boost::enable_shared_from_this<RemoteWorker> {
public:
    static constexpr size_t kMaxFrameSize = 2048;

    explicit RemoteWorker();
    virtual ~RemoteWorker();
    bool Start(uint16_t tcp_port, UserCallback clb);
    bool Stop();
    bool IsStarted();
    CLASS_NO_COPY_NO_MOVE(RemoteWorker)

private:
    static std::string BuffToStr(uint8_t* buff, size_t sz);
    void ServiceThread();
    void ScheduleSecondsTimer();
    void SecondsHandler(const boost::system::error_code& error);
    awaitable<void> ClientLoop(tcp_socket socket);
    awaitable<void> AsyncListen();
    boost::asio::io_service service_;  // must be first in init list
    std::thread thread_;
    boost::asio::steady_timer seconds_timer_;  // to keep alive service
    std::atomic<bool> started_;
    uint16_t port_;
    UserCallback user_clb_;
    tcp_socket listen_socket_;
    boost::asio::ip::address_v4 ip_address_;
    tcp_acceptor acceptor_;
    std::list<tcp_socket*> socket_storage_;
};
}  // namespace rmtwork