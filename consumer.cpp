#include "consumer.hpp"

namespace rmtwork {

Consumer::Consumer(UserCallback clb, size_t thr_count)
        : thr_count_{thr_count}
        , thr_pool_{}
        , clb_{clb} {}

}  // namespace rmtwork