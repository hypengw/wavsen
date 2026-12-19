module;
#include <rstd/macro.hpp>
module wavsen.image;

using namespace rstd::prelude;
using namespace rstd::literals;

namespace wavsen::image
{
namespace
{
class JpegHeaderReader {
    rstd::io::RangeReader input_;
    u64                   size_;
    const Cancellation&   cancel_;
    Limits                limits_;
    rstd::time::Instant   started_ = rstd::time::Instant::now();

public:
    JpegHeaderReader(const Source& source, const Cancellation& cancel, Limits limits)
        : input_(source.reader()), size_(source.size()), cancel_(cancel), limits_(limits) {}

    auto read(u64 offset, rstd::uint8_t* output, usize count) -> Result<empty, Error> {
        if (cancel_.cancelled()) return Err(Error::Cancelled);
        if (started_.elapsed().as_millis() > limits_.operation_ms) return Err(Error::ResourceLimit);
        const auto bytes = u64(count.to_primitive());
        if (offset > size_ || bytes > size_ - offset) return Err(Error::InvalidInput);
        // Large APP segments can be skipped by seeking without reading their payload.
        if (bytes > limits_.probe_bytes) return Err(Error::ResourceLimit);
        limits_.probe_bytes -= bytes;
        if (input_.seek(rstd::io::SeekFrom::from_start(offset)).is_err()) return Err(Error::Io);
        usize done;
        while (done < count) {
            auto target = mut_ref<u8[]>::from_raw_parts(
                reinterpret_cast<rstd::byte*>(output) + done.to_primitive(), count - done);
            auto n = input_.read(target);
            if (n.is_err()) return Err(Error::Io);
            if (*n == usize()) return Err(Error::InvalidInput);
            done += *n;
        }
        return Ok(empty {});
    }
};

auto exif_orientation(JpegHeaderReader& reader, u64 start, u64 size) -> Result<Option<u32>, Error> {
    if (size < u64(14)) return Ok(None());
    rstd::uint8_t head[14];
    rstd_try(reader.read(start, head, usize(14)));
    constexpr rstd::uint8_t exif[] { 'E', 'x', 'i', 'f', 0, 0 };
    if (rstd::mem::memcmp(head, exif, usize(6)) != 0) return Ok(None());
    const bool little = head[6] == 'I' && head[7] == 'I';
    if (! little && ! (head[6] == 'M' && head[7] == 'M')) return Ok(None());
    auto word = [&](const rstd::uint8_t* p) -> unsigned {
        return little ? unsigned(p[0]) | (unsigned(p[1]) << 8)
                      : (unsigned(p[0]) << 8) | unsigned(p[1]);
    };
    auto dword = [&](const rstd::uint8_t* p) -> rstd::uint32_t {
        return little ? rstd::uint32_t(word(p)) | (rstd::uint32_t(word(p + 2)) << 16)
                      : (rstd::uint32_t(word(p)) << 16) | rstd::uint32_t(word(p + 2));
    };
    if (word(head + 8) != 42) return Ok(None());
    auto offset = u64(dword(head + 10)) + u64(6);
    if (offset > size || size - offset < u64(2)) return Ok(None());
    rstd::uint8_t bytes[12];
    rstd_try(reader.read(start + offset, bytes, usize(2)));
    auto count = word(bytes);
    offset += u64(2);
    if (u64(count) > (size - offset) / u64(12)) return Ok(None());
    for (unsigned i = 0; i < count; ++i, offset += u64(12)) {
        rstd_try(reader.read(start + offset, bytes, usize(12)));
        if (word(bytes) != 0x112 || word(bytes + 2) != 3 || dword(bytes + 4) != 1) continue;
        auto orientation = word(bytes + 8);
        return Ok(orientation >= 1 && orientation <= 8 ? Some(u32(orientation)) : None());
    }
    return Ok(None());
}
} // namespace

auto JpegImage::open(Source source, const Cancellation& cancel, Limits limits)
    -> Result<JpegImage, Error> {
    if (cancel.cancelled()) return Err(Error::Cancelled);
    if (source.size() > limits.encoded_bytes) return Err(Error::ResourceLimit);
    JpegHeaderReader reader(source, cancel, limits);
    rstd::uint8_t    bytes[5];
    rstd_try(reader.read(u64(), bytes, usize(2)));
    if (bytes[0] != 0xff || bytes[1] != 0xd8) return Err(Error::InvalidInput);
    u32 width, height, orientation(1);
    u64 position(2);
    for (;;) {
        rstd_try(reader.read(position++, bytes, usize(1)));
        if (bytes[0] != 0xff) return Err(Error::InvalidInput);
        do {
            rstd_try(reader.read(position++, bytes, usize(1)));
        } while (bytes[0] == 0xff);
        const unsigned marker = bytes[0];
        if (marker == 0xda || marker == 0xd9) break;
        if (marker == 0x01 || (marker >= 0xd0 && marker <= 0xd7)) continue;
        if (marker == 0 || marker == 0xd8) return Err(Error::InvalidInput);
        rstd_try(reader.read(position, bytes, usize(2)));
        auto size = u64((unsigned(bytes[0]) << 8) | unsigned(bytes[1]));
        if (size < u64(2) || position > source.size() || size > source.size() - position)
            return Err(Error::InvalidInput);
        if (marker == 0xe1) {
            if (auto value = rstd_try(exif_orientation(reader, position + u64(2), size - u64(2))))
                orientation = *value;
        }
        if (marker >= 0xc0 && marker <= 0xcf && marker != 0xc4 && marker != 0xc8 &&
            marker != 0xcc) {
            if (size < u64(8)) return Err(Error::InvalidInput);
            rstd_try(reader.read(position + u64(2), bytes, usize(5)));
            height = u32((unsigned(bytes[1]) << 8) | unsigned(bytes[2]));
            width  = u32((unsigned(bytes[3]) << 8) | unsigned(bytes[4]));
        }
        position += size;
    }
    if (width == u32() || height == u32()) return Err(Error::InvalidInput);
    if (u64(width.to_primitive()) * u64(height.to_primitive()) > limits.source_pixels)
        return Err(Error::ResourceLimit);
    return Ok(JpegImage(rstd::move(source), width, height, orientation, limits));
}

auto JpegImage::info() const -> ImageInfo {
    return { orientation_ >= u32(5) ? height_ : width_,
             orientation_ >= u32(5) ? width_ : height_,
             u64(1),
             false };
}

auto JpegImage::decode(Budget budget, const Cancellation& cancel) const
    -> Result<DecodedImage, Error> {
    const auto started = rstd::time::Instant::now();
    auto       session = rstd_try(ImageSession::open_with_decoder(
        source_.clone(), budget.clone(), cancel.clone(), limits_, "mjpeg"_str));
    auto       decoded = rstd_try(session.next({ .output = DecodeOutput::StraightRgba8 }));
    if (decoded.is_none() || decoded->width != width_ || decoded->height != height_)
        return Err(Error::Decode);
    if (orientation_ == u32(1)) return Ok(rstd::move(*decoded));
    const auto display = info();
    const auto w = width_.to_primitive(), h = height_.to_primitive();
    const auto dw = display.width.to_primitive(), dh = display.height.to_primitive();
    auto pixels = rstd_try(Pixels::allocate(rstd::move(budget), usize(dw) * usize(dh) * usize(4)));
    for (unsigned y = 0; y < dh; ++y) {
        if (cancel.cancelled()) return Err(Error::Cancelled);
        if (started.elapsed().as_millis() > limits_.operation_ms) return Err(Error::ResourceLimit);
        for (unsigned x = 0; x < dw; ++x) {
            unsigned sx = x, sy = y;
            switch (orientation_.to_primitive()) {
            case 2: sx = w - 1 - x; break;
            case 3:
                sx = w - 1 - x;
                sy = h - 1 - y;
                break;
            case 4: sy = h - 1 - y; break;
            case 5:
                sx = y;
                sy = x;
                break;
            case 6:
                sx = y;
                sy = h - 1 - x;
                break;
            case 7:
                sx = w - 1 - y;
                sy = h - 1 - x;
                break;
            case 8:
                sx = w - 1 - y;
                sy = x;
                break;
            }
            rstd::mem::memcpy(pixels.data_mut() + (rstd::size_t(y) * dw + x) * 4,
                              decoded->pixels.data() +
                                  rstd::size_t(sy) * decoded->stride.to_primitive() + sx * 4,
                              usize(4));
        }
    }
    return Ok(DecodedImage { rstd::move(pixels),
                             display.width,
                             display.height,
                             u32(dw * 4),
                             decoded->index,
                             decoded->duration_us });
}
} // namespace wavsen::image
