#pragma once

namespace wavsen::tests::image
{
using namespace rstd::prelude;
using namespace rstd::literals;
using namespace wavsen::image;

template<rstd::size_t N>
auto image_bytes(const rstd::uint8_t (&data)[N]) -> Vec<u8> {
    return Vec<u8>::from(
        slice<u8>::from_raw_parts(reinterpret_cast<const rstd::byte*>(data), usize(N)));
}

auto prepared_bmp() -> Vec<u8> {
    Vec<u8> data;
    auto    byte = [&](unsigned value) {
        data.push(u8(value));
    };
    auto word = [&](unsigned value) {
        byte(value & 255);
        byte((value >> 8) & 255);
    };
    auto dword = [&](unsigned value) {
        word(value & 65535);
        word(value >> 16);
    };
    byte('B');
    byte('M');
    dword(62);
    dword(0);
    dword(54);
    dword(40);
    dword(2);
    dword(1);
    word(1);
    word(24);
    dword(0);
    dword(8);
    dword(0);
    dword(0);
    dword(0);
    dword(0);
    for (int value : array<int, 8> { 0, 0, 255, 0, 255, 0, 0, 0 }) byte(value);
    return data;
}

auto prepared_tga() -> Vec<u8> {
    constexpr rstd::uint8_t data[] { 0, 0, 2, 0,  0,    0, 0, 0,   0,   0, 0,   0, 2,
                                     0, 1, 0, 32, 0x28, 0, 0, 255, 128, 0, 255, 0, 0 };
    return image_bytes(data);
}

auto prepared_gif() -> Vec<u8> {
    auto                    data = Vec<u8>::from("GIF89a"_str.as_bytes());
    constexpr rstd::uint8_t header[] { 1, 0, 1, 0, 0x80, 0, 0, 255, 0, 0, 0, 255, 0 };
    data.extend_from_slice(image_bytes(header).as_slice());
    for (int index = 0; index < 2; ++index) {
        constexpr rstd::uint8_t control[] { 0x21, 0xf9, 4, 0, 1, 0, 0, 0, 0x2c, 0,
                                            0,    0,    0, 1, 0, 1, 0, 0, 2,    2 };
        data.extend_from_slice(image_bytes(control).as_slice());
        data.push(u8(index == 0 ? 0x44 : 0x4c));
        data.push(u8(1));
        data.push(u8());
    }
    data.push(u8(0x3b));
    return data;
}

auto prepared_webp_vp8l() -> Vec<u8> {
    constexpr rstd::uint8_t data[] { 0x52, 0x49, 0x46, 0x46, 0x1e, 0x00, 0x00, 0x00, 0x57, 0x45,
                                     0x42, 0x50, 0x56, 0x50, 0x38, 0x4c, 0x11, 0x00, 0x00, 0x00,
                                     0x2f, 0x01, 0x00, 0x00, 0x00, 0x0f, 0xb0, 0xff, 0xf3, 0x1f,
                                     0xf3, 0x1f, 0x15, 0x32, 0xa2, 0xff, 0x01, 0x00 };
    return image_bytes(data);
}

auto prepared_webp_vp8() -> Vec<u8> {
    constexpr rstd::uint8_t data[] { 0x52, 0x49, 0x46, 0x46, 0x44, 0x00, 0x00, 0x00, 0x57, 0x45,
                                     0x42, 0x50, 0x56, 0x50, 0x38, 0x20, 0x38, 0x00, 0x00, 0x00,
                                     0x50, 0x02, 0x00, 0x9d, 0x01, 0x2a, 0x01, 0x00, 0x01, 0x00,
                                     0x00, 0x00, 0x00, 0x25, 0xa0, 0x02, 0x74, 0xba, 0x01, 0xf8,
                                     0x01, 0xfa, 0x01, 0xfc, 0x00, 0x07, 0x90, 0x00, 0xfe, 0xff,
                                     0x6f, 0x56, 0xff, 0xfc, 0xb0, 0xfc, 0x7f, 0x52, 0x79, 0xff,
                                     0xcb, 0x10, 0xff, 0xff, 0x13, 0xd3, 0x9b, 0xc4, 0x54, 0xf2,
                                     0xbf, 0xfe, 0x26, 0x40, 0x00, 0x00 };
    return image_bytes(data);
}

auto prepared_webp_vp8x() -> Vec<u8> {
    constexpr rstd::uint8_t data[] { 0x52, 0x49, 0x46, 0x46, 0x30, 0x00, 0x00, 0x00, 0x57, 0x45,
                                     0x42, 0x50, 0x56, 0x50, 0x38, 0x58, 0x0a, 0x00, 0x00, 0x00,
                                     0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
                                     0x56, 0x50, 0x38, 0x4c, 0x11, 0x00, 0x00, 0x00, 0x2f, 0x01,
                                     0x00, 0x00, 0x00, 0x0f, 0xb0, 0xff, 0xf3, 0x1f, 0xf3, 0x1f,
                                     0x15, 0x32, 0xa2, 0xff, 0x01, 0x00 };
    return image_bytes(data);
}

auto prepared_ppm() -> Vec<u8> {
    auto data = Vec<u8>::from("P6\n# dimensions before pixels\n2 1\n255\n"_str.as_bytes());
    for (int value : array<int, 6> { 255, 0, 0, 0, 255, 0 }) data.push(u8(value));
    return data;
}

auto prepared_pgm16() -> Vec<u8> {
    auto data = Vec<u8>::from("P5\n2 1\n65535\n"_str.as_bytes());
    for (int value : array<int, 4> { 0x80, 0, 0xff, 0xff }) data.push(u8(value));
    return data;
}

auto prepared_psd() -> Vec<u8> {
    auto data = Vec<u8>::from("8BPS"_str.as_bytes());
    auto byte = [&](unsigned value) {
        data.push(u8(value));
    };
    auto word = [&](unsigned value) {
        byte((value >> 8) & 255);
        byte(value & 255);
    };
    auto dword = [&](unsigned value) {
        word(value >> 16);
        word(value & 65535);
    };
    word(1);
    for (int i = 0; i < 6; ++i) byte(0);
    word(3);
    dword(1);
    dword(2);
    word(8);
    word(3);
    dword(0);
    dword(0);
    dword(0);
    word(0);
    for (int value : array<int, 6> { 255, 0, 0, 255, 0, 0 }) byte(value);
    return data;
}

auto prepared_hdr(bool short_header = false) -> Vec<u8> {
    auto data = Vec<u8>::from((short_header ? "#?RGBE\n"_str : "#?RADIANCE\n"_str).as_bytes());
    data.extend_from_slice("FORMAT=32-bit_rle_rgbe\n\n-Y 1 +X 2\n"_str.as_bytes());
    for (int value : array<int, 8> { 128, 0, 0, 127, 0, 192, 0, 128 }) data.push(u8(value));
    return data;
}

auto prepared_png(const Budget& budget, bool sixteen) -> Vec<u8> {
    auto memory = Pixels::allocate(budget.clone(), usize(sixteen ? 16 : 8)).unwrap();
    if (sixteen) {
        constexpr rstd::uint8_t values[] { 0xff, 0xff, 0,    0,    0, 0, 0, 0x80,
                                           0,    0,    0xff, 0xff, 0, 0, 0, 0 };
        rstd::mem::memcpy(memory.data_mut(), values, usize(sizeof(values)));
    } else {
        constexpr rstd::uint8_t values[] { 255, 0, 0, 128, 0, 255, 0, 0 };
        rstd::mem::memcpy(memory.data_mut(), values, usize(sizeof(values)));
    }
    StillImage image { rstd::move(memory),
                       u32(sixteen ? 16 : 8),
                       { u32(2),
                         u32(1),
                         sixteen ? PixelFormat::Rgba16 : PixelFormat::Rgba8,
                         Encoding::Png,
                         u32(1),
                         true } };
    auto       encoded =
        encode(image, { Encoding::Png }, budget.clone(), Cancellation::make().unwrap()).unwrap();
    return Vec<u8>::from(slice<u8>::from_raw_parts(
        reinterpret_cast<const rstd::byte*>(encoded.data()), encoded.size()));
}

auto prepared_source(Vec<u8> bytes) -> Source {
    return Source::memory(rstd::bytes::Bytes::from_vec(rstd::move(bytes))).unwrap();
}

struct PreparedReadGuard {
    rstd::bytes::Bytes               bytes;
    usize                            header_size;
    rstd::sync::atomic::Atomic<bool> payload_allowed { false };

    PreparedReadGuard(Vec<u8> input, usize header)
        : bytes(rstd::bytes::Bytes::from_vec(rstd::move(input))), header_size(header) {}
};

struct PreparedReadAt {
    rstd::sync::Arc<PreparedReadGuard> state;

    auto read(mut_ref<u8[]> output, u64 offset) const -> rstd::io::Result<usize> {
        if (offset >= u64(state->bytes.len().to_primitive())) return Ok(usize());
        auto       first   = usize(offset.to_primitive());
        const auto allowed = state->payload_allowed.load(rstd::sync::atomic::Ordering::Relaxed)
                                 ? state->bytes.len()
                                 : state->header_size;
        if (first >= allowed)
            return Err(
                rstd::io::Error::from_kind(rstd::io::ErrorKind { rstd::io::ErrorKind::Other }));
        auto count = output.len().min(allowed - first).min(state->bytes.len() - first);
        rstd::mem::memcpy(output.as_raw_ptr(),
                          state->bytes.as_slice().as_raw_ptr() + first.to_primitive(),
                          count);
        return Ok(count);
    }
};
} // namespace wavsen::tests::image

namespace rstd
{
template<>
struct Impl<io::ReadAt, wavsen::tests::image::PreparedReadAt>
    : ImplBase<wavsen::tests::image::PreparedReadAt> {
    auto read_at(mut_ref<u8[]> output, u64 offset) const -> io::Result<usize> {
        return this->self().read(output, offset);
    }
    auto read_buf_at(io::BorrowedCursor output, u64 offset) const -> io::Result<empty> {
        auto count = this->self().read(output.ensure_init(), offset);
        if (count.is_err()) return Err(count.unwrap_err());
        (void)output.advance(*count);
        return Ok(empty {});
    }
};
} // namespace rstd

namespace wavsen::tests::image
{
void prepared_gif_animation(const Budget& budget) {
    // 3x1 canvas. The middle frame replaces one transparent pixel and restores it on disposal.
    constexpr rstd::uint8_t bytes[] {
        'G',  'I',  'F',  '8', '9', 'a',  3, 0, 1,    0,    0x81, 0, 0,    0,    0,    0,
        255,  0,    0,    0,   255, 0,    0, 0, 255,  0x21, 0xf9, 4, 5,    7,    0,    0,
        0,    0x2c, 0,    0,   0,   0,    3, 0, 1,    0,    0,    2, 3,    0x0c, 0x88, 2,
        0,    0x21, 0xf9, 4,   13,  50,   0, 0, 0,    0x2c, 1,    0, 0,    0,    1,    0,
        1,    0,    0,    2,   2,   0x54, 1, 0, 0x21, 0xf9, 4,    5, 9,    0,    0,    0,
        0x2c, 2,    0,    0,   0,   1,    0, 1, 0,    0,    2,    2, 0x5c, 1,    0,    0x3b
    };
    auto directory = rstd::fs::TempDir::make("wavsen-gif"_str).unwrap();
    auto path      = rstd::path::PathBuf::from(directory.path()).join("picture"_str);
    auto cancel    = Cancellation::make().unwrap();
    rstd::fs::write(path.as_path(), image_bytes(bytes).as_slice()).unwrap();
    auto prepared = PreparedImage::open(
                        Source::file(path.as_path()).unwrap(), cancel, { .probe_bytes = u64(128) })
                        .unwrap();
    rstd::fs::remove_file(path.as_path()).unwrap();
    rstd_assert(prepared.format() == ImageFormat::Gif);
    auto session = prepared.open_animation(budget.clone(), cancel).unwrap();
    for (int pass = 0; pass < 2; ++pass) {
        if (pass) session.reset().unwrap();
        for (int index = 0; index < 3; ++index) {
            auto frame = session.next({ .output = DecodeOutput::StraightRgba8 }).unwrap().unwrap();
            rstd_assert(frame.index == u64(index));
            rstd_assert(frame.width == u32(3) && frame.height == u32(1) && frame.stride == u32(12));
            rstd_assert(frame.duration_us == u64(index == 0 ? 70000 : index == 1 ? 500000 : 90000));
            const auto* p = frame.pixels.data();
            rstd_assert(p[0] == 255 && p[3] == 255);
            rstd_assert(index == 1 ? p[5] == 255 && p[7] == 255 : p[7] == 0);
            rstd_assert(index == 2 ? p[10] == 255 && p[11] == 255 : p[11] == 0);
        }
        rstd_assert(session.next().unwrap().is_none());
        rstd_assert(session.info().frame_count == u64(3));
    }
    auto still = PreparedImage::open(prepared_source(prepared_ppm()), cancel).unwrap();
    rstd_assert(still.open_animation(budget.clone(), cancel).unwrap_err() == Error::Unsupported);
    cancel.cancel();
    rstd_assert(prepared.open_animation(budget.clone(), cancel).unwrap_err() == Error::Cancelled);
    rstd_assert(session.reset().unwrap_err() == Error::Cancelled);
}

void prepared_image_formats(const Budget& budget) {
    struct Fixture {
        ref<str> name;
        Vec<u8>  bytes;
        u32      width, height;
        unsigned alpha      = 255;
        unsigned red        = 255;
        bool     two_colors = true;
        unsigned green      = 255;
    };
    Vec<Fixture> fixtures;
    fixtures.push({ "bmp"_str, prepared_bmp(), u32(2), u32(1) });
    fixtures.push({ "tga"_str, prepared_tga(), u32(2), u32(1), 128 });
    fixtures.push({ "gif"_str, prepared_gif(), u32(1), u32(1), 255, 255, false });
    fixtures.push({ "webp-vp8"_str, prepared_webp_vp8(), u32(1), u32(1), 255, 255, false });
    fixtures.push({ "webp-vp8l"_str, prepared_webp_vp8l(), u32(2), u32(1) });
    fixtures.push({ "webp-vp8x"_str, prepared_webp_vp8x(), u32(2), u32(1) });
    fixtures.push({ "ppm"_str, prepared_ppm(), u32(2), u32(1) });
    fixtures.push({ "psd"_str, prepared_psd(), u32(2), u32(1) });
    fixtures.push({ "hdr"_str, prepared_hdr(), u32(2), u32(1), 255, 136, true, 224 });
    fixtures.push({ "rgbe"_str, prepared_hdr(true), u32(2), u32(1), 255, 136, true, 224 });
    fixtures.push({ "png"_str, prepared_png(budget, false), u32(2), u32(1), 128 });
    fixtures.push({ "png16"_str, prepared_png(budget, true), u32(2), u32(1), 128 });
    auto directory = rstd::fs::TempDir::make("wavsen-prepared"_str).unwrap();
    auto cancel    = Cancellation::make().unwrap();
    for (auto& fixture : fixtures) {
        rstd::io::eprintln("prepared image {}", fixture.name);
        auto expected_green = fixture.green;
        auto expected_red   = fixture.red;
        auto check          = [&](DecodedImage decoded) {
            rstd_assert(decoded.width == fixture.width && decoded.height == fixture.height);
            rstd_assert(decoded.stride == fixture.width * u32(4));
            const auto* data = decoded.pixels.data();
            rstd_assert(data[0] >= expected_red - 1 && data[0] <= expected_red + 1);
            rstd_assert(data[1] <= 1 && data[2] <= 1);
            rstd_assert(data[3] >= fixture.alpha - 1 && data[3] <= fixture.alpha + 1);
            if (fixture.two_colors) {
                rstd_assert(data[4] <= 1 && data[5] >= expected_green - 1 &&
                            data[5] <= expected_green + 1);
                rstd_assert(data[6] <= 1);
                rstd_assert(data[7] == (fixture.alpha == 128 ? 0 : 255));
            }
        };
        {
            auto source   = prepared_source(Vec<u8>::from(fixture.bytes.as_slice()));
            auto prepared = PreparedImage::open(rstd::move(source), cancel).unwrap();
            rstd_assert(prepared.info().width == fixture.width &&
                        prepared.info().height == fixture.height);
            auto clone = prepared.clone();
            check(prepared.decode(budget.clone(), cancel).unwrap());
            check(clone.decode(budget.clone(), cancel).unwrap());
        }
        rstd_assert(budget.statistics().live_bytes == usize());
        {
            auto filename = rstd::format("sample.{}", fixture.name);
            auto path     = rstd::path::PathBuf::from(directory.path()).join(filename.as_str());
            rstd::fs::write(path.as_path(), fixture.bytes.as_slice()).unwrap();
            auto prepared =
                PreparedImage::open(Source::file(path.as_path()).unwrap(), cancel).unwrap();
            rstd::fs::remove_file(path.as_path()).unwrap();
            check(prepared.decode(budget.clone(), cancel).unwrap());
        }
        rstd_assert(budget.statistics().live_bytes == usize());
    }
    {
        auto prepared = PreparedImage::open(prepared_source(prepared_pgm16()), cancel).unwrap();
        auto decoded  = prepared.decode(budget.clone(), cancel).unwrap();
        rstd_assert(decoded.width == u32(2) && decoded.height == u32(1));
        for (unsigned channel = 0; channel < 3; ++channel) {
            rstd_assert(decoded.pixels.data()[channel] >= 127 &&
                        decoded.pixels.data()[channel] <= 129);
            rstd_assert(decoded.pixels.data()[channel + 4] == 255);
        }
        rstd_assert(decoded.pixels.data()[3] == 255 && decoded.pixels.data()[7] == 255);
    }
    rstd_assert(budget.statistics().live_bytes == usize());
}

void prepared_image_description(const Budget& budget) {
    auto cancel = Cancellation::make().unwrap();
    auto bytes  = prepared_png(budget, false);
    auto state  = rstd::sync::Arc<PreparedReadGuard>::make(rstd::move(bytes), usize(33));
    state->payload_allowed.store(true, rstd::sync::atomic::Ordering::Relaxed);
    auto range =
        rstd::io::ReadRange::make(rstd::io::SharedReadAt::make(PreparedReadAt { state.clone() }),
                                  u64(),
                                  u64(state->bytes.len().to_primitive()))
            .unwrap();
    auto prepared = PreparedImage::open(Source::reader(rstd::move(range)), cancel).unwrap();
    rstd_assert(prepared.info().width == u32(2) && prepared.info().height == u32(1));
    auto clone = prepared.clone();
    state->payload_allowed.store(false, rstd::sync::atomic::Ordering::Relaxed);
    rstd_assert(prepared.decode(budget.clone(), cancel).is_err());
    rstd_assert(budget.statistics().live_bytes == usize());
    state->payload_allowed.store(true, rstd::sync::atomic::Ordering::Relaxed);
    {
        auto decoded = clone.decode(budget.clone(), cancel).unwrap();
        rstd_assert(decoded.pixels.data()[0] == 255 && decoded.pixels.data()[3] == 128);
    }
    rstd_assert(budget.statistics().live_bytes == usize());

    auto corrupt = prepared_png(budget, false);
    for (usize i(33); i < corrupt.len(); ++i) corrupt[i] = u8();
    auto description = PreparedImage::open(prepared_source(rstd::move(corrupt)), cancel).unwrap();
    rstd_assert(description.info().width == u32(2) && description.info().height == u32(1));
    rstd_assert(description.decode(budget.clone(), cancel).is_err());
    rstd_assert(budget.statistics().live_bytes == usize());

    auto png              = prepared_png(budget, false);
    auto limited          = Limits {};
    limited.encoded_bytes = u64(png.len().to_primitive() - 1);
    rstd_assert(PreparedImage::open(prepared_source(Vec<u8>::from(png.as_slice())), cancel, limited)
                    .unwrap_err() == Error::ResourceLimit);
    limited               = Limits {};
    limited.source_pixels = u64(1);
    rstd_assert(PreparedImage::open(prepared_source(Vec<u8>::from(png.as_slice())), cancel, limited)
                    .unwrap_err() == Error::ResourceLimit);
    limited             = Limits {};
    limited.probe_bytes = u64(8);
    rstd_assert(PreparedImage::open(prepared_source(Vec<u8>::from(png.as_slice())), cancel, limited)
                    .unwrap_err() == Error::ResourceLimit);
    limited              = Limits {};
    limited.output_bytes = u64(7);
    auto small_output =
        PreparedImage::open(prepared_source(Vec<u8>::from(png.as_slice())), cancel, limited);
    if (small_output.is_err()) {
        rstd_assert(small_output.unwrap_err() == Error::ResourceLimit);
    } else {
        rstd_assert(small_output->decode(budget.clone(), cancel).unwrap_err() ==
                    Error::ResourceLimit);
    }
    auto full = PreparedImage::open(prepared_source(rstd::move(png)), cancel).unwrap();
    {
        auto decoded = full.decode(budget.clone(), cancel).unwrap();
        rstd_assert(budget.statistics().live_bytes > usize());
        auto released = rstd::thread::spawn([decoded = rstd::move(decoded)]() {
                        }).unwrap();
        rstd::move(released).join().unwrap();
    }
    rstd_assert(budget.statistics().live_bytes == usize());
    auto tiny = Budget::try_make(usize(1)).unwrap();
    rstd_assert(full.decode(tiny.clone(), cancel).unwrap_err() == Error::ResourceLimit);
    rstd_assert(tiny.statistics().live_bytes == usize());
    cancel.cancel();
    rstd_assert(full.decode(budget.clone(), cancel).unwrap_err() == Error::Cancelled);
    rstd_assert(PreparedImage::open(prepared_source(prepared_bmp()), cancel).unwrap_err() ==
                Error::Cancelled);
    cancel = Cancellation::make().unwrap();

    auto header = prepared_bmp();
    header.truncate(usize(26));
    auto partial = PreparedImage::open(prepared_source(rstd::move(header)), cancel);
    rstd_assert(partial.unwrap_err() == Error::InvalidInput);
    auto malformed = Vec<u8>::from("not an image"_str.as_bytes());
    rstd_assert(PreparedImage::open(prepared_source(rstd::move(malformed)), cancel).is_err());
    auto zero_width = prepared_png(budget, false);
    for (usize i(16); i < usize(20); ++i) zero_width[i] = u8();
    rstd_assert(PreparedImage::open(prepared_source(rstd::move(zero_width)), cancel).is_err());
    constexpr rstd::uint8_t pic[] { 0x53, 0x80, 0xf6, 0x34, 0, 0, 0, 0 };
    rstd_assert(PreparedImage::open(prepared_source(image_bytes(pic)), cancel).unwrap_err() ==
                Error::Unsupported);
    auto missing_format = Vec<u8>::from("#?RADIANCE\n\n-Y 1 +X 2\n"_str.as_bytes());
    missing_format.resize(missing_format.len() + usize(8), u8());
    rstd_assert(PreparedImage::open(prepared_source(rstd::move(missing_format)), cancel).is_err());
    auto xyze = Vec<u8>::from("#?RADIANCE\nFORMAT=32-bit_rle_xyze\n\n-Y 1 +X 2\n"_str.as_bytes());
    xyze.resize(xyze.len() + usize(8), u8());
    rstd_assert(PreparedImage::open(prepared_source(rstd::move(xyze)), cancel).unwrap_err() ==
                Error::Unsupported);
    auto animated_webp       = prepared_webp_vp8x();
    animated_webp[usize(20)] = u8(0x02);
    rstd_assert(PreparedImage::identify(animated_webp.as_slice()) == Some(ImageFormat::Webp));
    rstd_assert(
        PreparedImage::open(prepared_source(rstd::move(animated_webp)), cancel).unwrap_err() ==
        Error::Unsupported);
    auto webp = PreparedImage::open(prepared_source(prepared_webp_vp8l()), cancel).unwrap();
    rstd_assert(webp.format() == ImageFormat::Webp);
    auto truncated_webp = prepared_webp_vp8l();
    truncated_webp.truncate(usize(20));
    rstd_assert(
        PreparedImage::open(prepared_source(rstd::move(truncated_webp)), cancel).unwrap_err() ==
        Error::InvalidInput);
    auto bad_webp       = prepared_webp_vp8();
    bad_webp[usize(23)] = u8();
    rstd_assert(PreparedImage::open(prepared_source(rstd::move(bad_webp)), cancel).unwrap_err() ==
                Error::InvalidInput);
}
} // namespace wavsen::tests::image
