#if LITO_FEAT_VIDEO
#    include <rstd/macro.hpp>

import rstd;
import wavsen.video;

namespace wavsen::tests::decode_thread_count
{

int run(int, char**) {
    using wavsen::video::detail::sw_decode_thread_count;

    /* Resolution buckets and their boundaries. These lock in both the policy and the
     * direction of the comparisons: an inverted threshold fails here. */
    rstd_assert(sw_decode_thread_count(640, 360, 345'600, 16) == 4);
    rstd_assert(sw_decode_thread_count(1280, 720, 1'382'400, 16) == 4);
    rstd_assert(sw_decode_thread_count(1920, 1080, 3'110'400, 16) == 4);
    rstd_assert(sw_decode_thread_count(1920, 1080, 6'220'800, 16) == 4);
    rstd_assert(sw_decode_thread_count(1000, 2100, 3'150'000, 16) == 4);
    rstd_assert(sw_decode_thread_count(1000, 2101, 3'151'500, 16) == 6);
    rstd_assert(sw_decode_thread_count(2560, 1440, 5'529'600, 16) == 6);
    rstd_assert(sw_decode_thread_count(3840, 2160, 12'441'600, 16) == 6);
    rstd_assert(sw_decode_thread_count(4096, 2160, 13'271'040, 16) == 6);
    rstd_assert(sw_decode_thread_count(1000, 9000, 13'500'000, 16) == 6);
    rstd_assert(sw_decode_thread_count(1000, 9001, 13'501'500, 16) == 4);
    rstd_assert(sw_decode_thread_count(5120, 2880, 22'118'400, 16) == 4);
    rstd_assert(sw_decode_thread_count(7680, 4320, 49'766'400, 16) == 2);
    rstd_assert(sw_decode_thread_count(0, 0, 0, 16) == 4);
    rstd_assert(sw_decode_thread_count(2'147'483'647, 2'147'483'647, 0, 16) == 4);

    /* 10-bit buffers are twice the size; the frame-buffer budget lowers the count. */
    rstd_assert(sw_decode_thread_count(3840, 2160, 24'883'200, 16) == 4);
    rstd_assert(sw_decode_thread_count(5120, 2880, 44'236'800, 16) == 2);
    rstd_assert(sw_decode_thread_count(7680, 4320, 99'532'800, 16) == 2);
    rstd_assert(sw_decode_thread_count(3840, 2160, 1'073'741'824, 16) == 2);

    /* An unknown frame size keeps the resolution bucket. */
    rstd_assert(sw_decode_thread_count(3840, 2160, 0, 16) == 6);
    rstd_assert(sw_decode_thread_count(3840, 2160, -1, 16) == 6);

    /* The CPU cap only lowers the worker count, never raises it. */
    rstd_assert(sw_decode_thread_count(1920, 1080, 3'110'400, 2) == 2);
    rstd_assert(sw_decode_thread_count(1920, 1080, 6'220'800, 1) == 1);
    rstd_assert(sw_decode_thread_count(3840, 2160, 12'441'600, 3) == 3);
    rstd_assert(sw_decode_thread_count(3840, 2160, 12'441'600, 4) == 4);
    rstd_assert(sw_decode_thread_count(3840, 2160, 12'441'600, 32) == 6);
    rstd_assert(sw_decode_thread_count(3840, 2160, 24'883'200, 2) == 2);
    rstd_assert(sw_decode_thread_count(5120, 2880, 44'236'800, 1) == 1);

    /* A non-positive count means "unknown"; keep the resolution policy. */
    rstd_assert(sw_decode_thread_count(1920, 1080, 3'110'400, 0) == 4);
    rstd_assert(sw_decode_thread_count(2560, 1440, 5'529'600, -1) == 6);

    return 0;
}

} // namespace wavsen::tests::decode_thread_count
#endif
