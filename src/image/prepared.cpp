module;
#include <rstd/macro.hpp>
module wavsen.image;

using namespace rstd::prelude;
using namespace rstd::literals;

namespace wavsen::image
{
namespace
{
class HeaderReader {
    rstd::io::RangeReader input_;
    u64                   size_;
    const Cancellation&   cancel_;
    Limits                limits_;
    rstd::time::Instant   started_ = rstd::time::Instant::now();
    rstd::uint8_t         cache_[512] {};
    u64                   cache_offset_;
    usize                 cache_size_;

public:
    HeaderReader(const Source& source, const Cancellation& cancel, Limits limits)
        : input_(source.reader()), size_(source.size()), cancel_(cancel), limits_(limits) {}

    auto read(u64 offset, rstd::uint8_t* output, usize count) -> Result<empty, Error> {
        if (cancel_.cancelled()) return Err(Error::Cancelled);
        if (started_.elapsed().as_millis() > limits_.operation_ms) return Err(Error::ResourceLimit);
        if (offset > size_ || u64(count.to_primitive()) > size_ - offset)
            return Err(Error::InvalidInput);
        if (offset + u64(count.to_primitive()) > limits_.probe_bytes)
            return Err(Error::ResourceLimit);
        if (count > usize(sizeof(cache_))) return Err(Error::ResourceLimit);
        if (offset < cache_offset_ ||
            offset + u64(count.to_primitive()) > cache_offset_ + u64(cache_size_.to_primitive())) {
            if (input_.seek(rstd::io::SeekFrom::from_start(offset)).is_err()) return Err(Error::Io);
            cache_offset_   = offset;
            cache_size_     = usize();
            const auto size = count;
            while (cache_size_ < size) {
                auto bytes = mut_ref<u8[]>::from_raw_parts(reinterpret_cast<rstd::byte*>(cache_) +
                                                               cache_size_.to_primitive(),
                                                           size - cache_size_);
                auto n     = input_.read(bytes);
                if (n.is_err()) return Err(Error::Io);
                if (*n == usize()) return Err(Error::InvalidInput);
                cache_size_ += *n;
            }
        }
        rstd::mem::memcpy(output, cache_ + (offset - cache_offset_).to_primitive(), count);
        return Ok(empty {});
    }

    auto byte(u64 offset) -> Result<unsigned, Error> {
        rstd::uint8_t value;
        rstd_try(read(offset, &value, usize(1)));
        return Ok(unsigned(value));
    }
};

auto be16(const rstd::uint8_t* p) -> unsigned { return (unsigned(p[0]) << 8) | unsigned(p[1]); }
auto le16(const rstd::uint8_t* p) -> unsigned { return unsigned(p[0]) | (unsigned(p[1]) << 8); }
auto be32(const rstd::uint8_t* p) -> rstd::uint32_t {
    return (rstd::uint32_t(be16(p)) << 16) | rstd::uint32_t(be16(p + 2));
}
auto le32(const rstd::uint8_t* p) -> rstd::uint32_t {
    return rstd::uint32_t(le16(p)) | (rstd::uint32_t(le16(p + 2)) << 16);
}
bool space(unsigned c) { return c == ' ' || (c >= 9 && c <= 13); }

auto number(HeaderReader& reader, u64& offset) -> Result<u32, Error> {
    unsigned c;
    for (;;) {
        c = rstd_try(reader.byte(offset));
        if (space(c)) {
            ++offset;
            continue;
        }
        if (c != '#') break;
        do {
            c = rstd_try(reader.byte(++offset));
        } while (c != '\n');
    }
    unsigned value = 0, digits = 0;
    while (c >= '0' && c <= '9') {
        if (value > (0x7fffffffU - (c - '0')) / 10) return Err(Error::ResourceLimit);
        value = value * 10 + c - '0';
        ++digits;
        c = rstd_try(reader.byte(++offset));
    }
    if (! digits || ! space(c)) return Err(Error::InvalidInput);
    return Ok(u32(value));
}

auto line(HeaderReader& reader, u64& offset, rstd::uint8_t* bytes, usize capacity)
    -> Result<usize, Error> {
    usize length;
    for (;;) {
        auto c = rstd_try(reader.byte(offset++));
        if (c == '\n') return Ok(length);
        if (c == '\r') continue;
        if (length < capacity) bytes[length.to_primitive()] = static_cast<rstd::uint8_t>(c);
        ++length;
    }
}

struct Header {
    ImageInfo   info;
    ref<str>    decoder;
    ImageFormat format;
};

auto describe(HeaderReader& reader, const Source& source) -> Result<Header, Error> {
    rstd::uint8_t bytes[128] {};
    const auto    prefix_size = usize(16).min(usize(source.size().to_primitive()));
    rstd_try(reader.read(u64(), bytes, prefix_size));
    const auto format =
        PreparedImage::identify(
            slice<u8>::from_raw_parts(reinterpret_cast<const byte*>(bytes), prefix_size))
            .unwrap_or(ImageFormat::Targa);
    if (format == ImageFormat::Png) {
        rstd_try(reader.read(u64(), bytes, usize(33)));
        if (rstd::mem::memcmp(bytes, "\x89PNG\r\n\x1a\n", usize(8)) || be32(bytes + 8) != 13 ||
            rstd::mem::memcmp(bytes + 12, "IHDR", usize(4)))
            return Err(Error::InvalidInput);
        return Ok(Header {
            { u32(be32(bytes + 16)), u32(be32(bytes + 20)), u64(1), false }, "png"_str, format });
    }
    if (format == ImageFormat::Bmp) {
        rstd_try(reader.read(u64(), bytes, usize(26)));
        auto dib = le32(bytes + 14);
        if (dib == 12)
            return Ok(Header { { u32(le16(bytes + 18)), u32(le16(bytes + 20)), u64(1), false },
                               "bmp"_str,
                               format });
        if (dib != 40 && dib != 56 && dib != 108 && dib != 124) return Err(Error::Unsupported);
        rstd_try(reader.read(u64(), bytes, usize(54)));
        auto width = le32(bytes + 18), height = le32(bytes + 22);
        if (width & 0x80000000U) return Err(Error::InvalidInput);
        if (height & 0x80000000U) height = ~height + 1;
        return Ok(Header { { u32(width), u32(height), u64(1), false }, "bmp"_str, format });
    }
    if (format == ImageFormat::Gif) {
        rstd_try(reader.read(u64(), bytes, usize(13)));
        if (rstd::mem::memcmp(bytes, "GIF87a", usize(6)) &&
            rstd::mem::memcmp(bytes, "GIF89a", usize(6)))
            return Err(Error::InvalidInput);
        return Ok(Header {
            { u32(le16(bytes + 6)), u32(le16(bytes + 8)), u64(1), false }, "gif"_str, format });
    }
    if (format == ImageFormat::Webp) {
        rstd_try(reader.read(u64(), bytes, usize(20)));
        const auto chunk_size = le32(bytes + 16);
        if (! rstd::mem::memcmp(bytes + 12, "VP8 ", usize(4))) {
            if (chunk_size < 10) return Err(Error::InvalidInput);
            rstd_try(reader.read(u64(), bytes, usize(30)));
            if ((bytes[20] & 1) || bytes[23] != 0x9d || bytes[24] != 0x01 || bytes[25] != 0x2a)
                return Err(Error::InvalidInput);
            return Ok(Header {
                { u32(le16(bytes + 26) & 0x3fff), u32(le16(bytes + 28) & 0x3fff), u64(1), false },
                "webp"_str,
                format });
        }
        if (! rstd::mem::memcmp(bytes + 12, "VP8L", usize(4))) {
            if (chunk_size < 5) return Err(Error::InvalidInput);
            rstd_try(reader.read(u64(), bytes, usize(25)));
            if (bytes[20] != 0x2f) return Err(Error::InvalidInput);
            const auto bits = le32(bytes + 21);
            if (bits >> 29) return Err(Error::Unsupported);
            return Ok(Header {
                { u32((bits & 0x3fffU) + 1U), u32(((bits >> 14) & 0x3fffU) + 1U), u64(1), false },
                "webp"_str,
                format });
        }
        if (! rstd::mem::memcmp(bytes + 12, "VP8X", usize(4))) {
            if (chunk_size != 10) return Err(Error::InvalidInput);
            rstd_try(reader.read(u64(), bytes, usize(30)));
            if (bytes[20] & 0x02) return Err(Error::Unsupported);
            const auto width  = (rstd::uint32_t(bytes[24]) | (rstd::uint32_t(bytes[25]) << 8) |
                                 (rstd::uint32_t(bytes[26]) << 16)) +
                                1U;
            const auto height = (rstd::uint32_t(bytes[27]) | (rstd::uint32_t(bytes[28]) << 8) |
                                 (rstd::uint32_t(bytes[29]) << 16)) +
                                1U;
            return Ok(Header { { u32(width), u32(height), u64(1), false }, "webp"_str, format });
        }
        return Err(Error::InvalidInput);
    }
    if (format == ImageFormat::Psd) {
        rstd_try(reader.read(u64(), bytes, usize(26)));
        if (bytes[3] != 'S' || be16(bytes + 4) != 1) return Err(Error::InvalidInput);
        for (int i = 6; i < 12; ++i)
            if (bytes[i]) return Err(Error::InvalidInput);
        if (be16(bytes + 12) < 1 || be16(bytes + 12) > 16 ||
            (be16(bytes + 22) != 8 && be16(bytes + 22) != 16))
            return Err(Error::Unsupported);
        return Ok(Header {
            { u32(be32(bytes + 18)), u32(be32(bytes + 14)), u64(1), false }, "psd"_str, format });
    }
    if (format == ImageFormat::Pgm || format == ImageFormat::Ppm) {
        if (! space(bytes[2])) return Err(Error::InvalidInput);
        const auto gray = bytes[1] == '5';
        u64        offset(2);
        const auto width  = rstd_try(number(reader, offset));
        const auto height = rstd_try(number(reader, offset));
        const auto maxval = rstd_try(number(reader, offset));
        if (maxval == u32() || maxval > u32(65535)) return Err(Error::InvalidInput);
        return Ok(
            Header { { width, height, u64(1), false }, gray ? "pgm"_str : "ppm"_str, format });
    }
    if (format == ImageFormat::Hdr) {
        u64  offset;
        auto size = rstd_try(line(reader, offset, bytes, usize(sizeof(bytes))));
        if ((size != usize(10) || rstd::mem::memcmp(bytes, "#?RADIANCE", usize(10))) &&
            (size != usize(6) || rstd::mem::memcmp(bytes, "#?RGBE", usize(6))))
            return Err(Error::Unsupported);
        bool format_found {};
        do {
            size = rstd_try(line(reader, offset, bytes, usize(sizeof(bytes))));
            if (size >= usize(7) && ! rstd::mem::memcmp(bytes, "FORMAT=", usize(7))) {
                if (size != usize(22) ||
                    rstd::mem::memcmp(bytes, "FORMAT=32-bit_rle_rgbe", usize(22)))
                    return Err(Error::Unsupported);
                format_found = true;
            }
        } while (size != usize());
        if (! format_found) return Err(Error::InvalidInput);
        rstd_try(reader.read(offset, bytes, usize(2)));
        if (bytes[0] != '-' || bytes[1] != 'Y') return Err(Error::Unsupported);
        offset += u64(2);
        const auto height = rstd_try(number(reader, offset));
        while (space(rstd_try(reader.byte(offset)))) ++offset;
        rstd_try(reader.read(offset, bytes, usize(2)));
        if (bytes[0] != '+' || bytes[1] != 'X') return Err(Error::Unsupported);
        offset += u64(2);
        const auto width = rstd_try(number(reader, offset));
        return Ok(Header { { width, height, u64(1), false }, "hdr"_str, format });
    }
    if (format == ImageFormat::SoftimagePic || format == ImageFormat::Tiff)
        return Err(Error::Unsupported);
    rstd_try(reader.read(u64(), bytes, usize(18)));
    const auto type = bytes[2], depth = bytes[16];
    const bool indexed = type == 1 || type == 9;
    const bool rgb     = type == 2 || type == 10;
    const bool gray    = type == 3 || type == 11;
    if ((! indexed && ! rgb && ! gray) || bytes[1] > 1 || (bytes[17] & 0xc0) ||
        (indexed && (! bytes[1] || (depth != 8 && depth != 16))) ||
        (rgb && depth != 15 && depth != 16 && depth != 24 && depth != 32) ||
        (gray && depth != 8 && depth != 16))
        return Err(Error::Unsupported);
    return Ok(Header { { u32(le16(bytes + 12)), u32(le16(bytes + 14)), u64(1), false },
                       "targa"_str,
                       ImageFormat::Targa });
}
} // namespace

auto PreparedImage::identify(slice<u8> bytes) -> Option<ImageFormat> {
    const auto* p       = reinterpret_cast<const rstd::uint8_t*>(bytes.as_raw_ptr());
    auto        matches = [&](const char* signature, usize count) {
        return bytes.len() >= count && ! rstd::mem::memcmp(p, signature, count);
    };
    if (matches("\xff\xd8\xff", usize(3))) return Some(ImageFormat::Jpeg);
    if (matches("\x89PNG\r\n\x1a\n", usize(8))) return Some(ImageFormat::Png);
    if (matches("BM", usize(2))) return Some(ImageFormat::Bmp);
    if (matches("GIF87a", usize(6)) || matches("GIF89a", usize(6))) return Some(ImageFormat::Gif);
    if (bytes.len() >= usize(12) && ! rstd::mem::memcmp(p, "RIFF", usize(4)) &&
        ! rstd::mem::memcmp(p + 8, "WEBP", usize(4)))
        return Some(ImageFormat::Webp);
    if (matches("8BPS", usize(4))) return Some(ImageFormat::Psd);
    if (bytes.len() >= usize(3) && p[0] == 'P' && space(p[2])) {
        if (p[1] == '5') return Some(ImageFormat::Pgm);
        if (p[1] == '6') return Some(ImageFormat::Ppm);
    }
    if (matches("#?RADIANCE", usize(10)) || matches("#?RGBE", usize(6)))
        return Some(ImageFormat::Hdr);
    if (matches("II\x2a\0", usize(4)) || matches("MM\0\x2a", usize(4)))
        return Some(ImageFormat::Tiff);
    if (matches("\x53\x80\xf6\x34", usize(4))) return Some(ImageFormat::SoftimagePic);
    return None();
}

struct PreparedImage::Impl {
    Source            source;
    Limits            limits;
    ImageInfo         info;
    Option<JpegImage> jpeg;
    ref<str>          decoder;
    ImageFormat       format;

    Impl(Source input, Limits l, ImageInfo metadata, Option<JpegImage> image, ref<str> name,
         ImageFormat f)
        : source(rstd::move(input)),
          limits(l),
          info(metadata),
          jpeg(rstd::move(image)),
          decoder(rstd::move(name)),
          format(f) {}

    auto session(Budget budget, const Cancellation& cancel) const -> Result<ImageSession, Error> {
        return ImageSession::open_with_decoder(
            source.clone(), rstd::move(budget), cancel.clone(), limits, decoder);
    }
};

PreparedImage::PreparedImage(rstd::sync::Arc<Impl> impl): impl_(rstd::move(impl)) {}
PreparedImage::PreparedImage(PreparedImage&&) noexcept                    = default;
auto PreparedImage::operator=(PreparedImage&&) noexcept -> PreparedImage& = default;
PreparedImage::~PreparedImage()                                           = default;
auto PreparedImage::clone() const -> PreparedImage { return PreparedImage(impl_.clone()); }

auto PreparedImage::open(Source source, const Cancellation& cancel, Limits limits)
    -> Result<PreparedImage, Error> {
    if (cancel.cancelled()) return Err(Error::Cancelled);
    if (source.size() == u64()) return Err(Error::InvalidInput);
    if (source.size() > limits.encoded_bytes) return Err(Error::ResourceLimit);
    HeaderReader  reader(source, cancel, limits);
    rstd::uint8_t magic[3] {};
    rstd_try(reader.read(u64(), magic, usize(3)));
    Option<JpegImage> jpeg;
    Header            header;
    if (identify(slice<u8>::from_raw_parts(reinterpret_cast<const byte*>(magic), usize(3))) ==
        Some(ImageFormat::Jpeg)) {
        auto jpeg_limits = limits;
        jpeg_limits.probe_bytes -= u64(sizeof(magic));
        jpeg   = Some(rstd_try(JpegImage::open(source.clone(), cancel, jpeg_limits)));
        header = { jpeg->info(), {}, ImageFormat::Jpeg };
    } else {
        header = rstd_try(describe(reader, source));
    }
    const auto info = header.info;
    if (info.width == u32() || info.height == u32() || info.width > u32(0x7fffffff) ||
        info.height > u32(0x7fffffff))
        return Err(Error::InvalidInput);
    if (u64(info.width.to_primitive()) * u64(info.height.to_primitive()) > limits.source_pixels)
        return Err(Error::ResourceLimit);
    if (u64(info.width.to_primitive()) * u64(info.height.to_primitive()) * u64(4) >
        limits.output_bytes)
        return Err(Error::ResourceLimit);
    auto prepared = rstd::sync::Arc<Impl>::try_make(
        rstd::move(source), limits, info, rstd::move(jpeg), header.decoder, header.format);
    if (prepared.is_err()) return Err(Error::ResourceLimit);
    return Ok(PreparedImage(rstd::move(prepared).unwrap()));
}

auto PreparedImage::info() const -> ImageInfo { return impl_->info; }
auto PreparedImage::format() const -> ImageFormat { return impl_->format; }

auto PreparedImage::open_animation(Budget budget, const Cancellation& cancel) const
    -> Result<ImageSession, Error> {
    if (impl_->format != ImageFormat::Gif) return Err(Error::Unsupported);
    return impl_->session(rstd::move(budget), cancel);
}

auto PreparedImage::decode(Budget budget, const Cancellation& cancel) const
    -> Result<DecodedImage, Error> {
    if (impl_->jpeg) return impl_->jpeg->decode(rstd::move(budget), cancel);
    auto session = rstd_try(impl_->session(rstd::move(budget), cancel));
    auto image   = rstd_try(session.next({ .output = DecodeOutput::StraightRgba8 }));
    if (image.is_none() || image->width != impl_->info.width || image->height != impl_->info.height)
        return Err(Error::Decode);
    return Ok(rstd::move(*image));
}
} // namespace wavsen::image
