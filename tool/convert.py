from pathlib import Path
from PIL import Image

SRC_IMAGE = "sample.png"  # 元画像（1920x1080 推奨）
OUT_H = "test_images.h"
OUT_C = "test_images.c"

RESOLUTIONS = [
    ("1080p",      1920, 1080),
    ("720p",       1280, 720),
    ("480p_wide",  854,  480),
    ("480p_std",   640,  480),
]

def build_header() -> str:
    lines = [
        "#pragma once",
        "#include <types.h>",
        "",
        "typedef struct {",
        "    const char *name;",
        "    uint32_t width;",
        "    uint32_t height;",
        "    const uint32_t *pixels;",
        "} test_image_t;",
        "",
    ]
    for name, w, h in RESOLUTIONS:
        upper = name.upper()
        lines.extend([
            f"#define IMG_{upper}_WIDTH  {w}",
            f"#define IMG_{upper}_HEIGHT {h}",
            f"extern const uint32_t g_img_{name}[{w} * {h}];",
            "",
        ])

    lines.extend([
        f"#define TEST_IMAGE_COUNT {len(RESOLUTIONS)}",
        "extern const test_image_t g_test_images[TEST_IMAGE_COUNT];",
        "",
        "const test_image_t *find_test_image(uint32_t width, uint32_t height);",
        "",
    ])
    return "\n".join(lines)

def image_to_c_array(img: Image.Image, name: str) -> str:
    w, h = img.size
    rgba = img.convert("RGBA").getdata()

    lines = [f"const uint32_t g_img_{name}[{w} * {h}] = {{"]
    row = []
    for r, g, b, a in rgba:
        argb = (a << 24) | (r << 16) | (g << 8) | b
        row.append(f"0x{argb:08X}")
        if len(row) == 16:
            lines.append("    " + ", ".join(row) + ",")
            row = []
    if row:
        lines.append("    " + ", ".join(row) + ",")
    lines.append("};\n")
    return "\n".join(lines)

def build_source(base_img: Image.Image) -> str:
    lines = [
        '#include "test_images.h"',
        "#include <types.h>",
        "",
    ]

    for name, w, h in RESOLUTIONS:
        resized = base_img.resize((w, h), Image.Resampling.LANCZOS)
        lines.append(image_to_c_array(resized, name))

    lines.append("const test_image_t g_test_images[TEST_IMAGE_COUNT] = {")
    for name, w, h in RESOLUTIONS:
        upper = name.upper()
        lines.append(
            f'    {{ "{name}", IMG_{upper}_WIDTH, IMG_{upper}_HEIGHT, g_img_{name} }},'
        )
    lines.extend([
        "};",
        "",
        "const test_image_t *find_test_image(uint32_t width, uint32_t height) {",
        "    for (uint32_t i = 0; i < TEST_IMAGE_COUNT; i++) {",
        "        if (g_test_images[i].width == width && g_test_images[i].height == height) {",
        "            return &g_test_images[i];",
        "        }",
        "    }",
        "    return NULL;",
        "}",
        "",
    ])
    return "\n".join(lines)

def main():
    base_img = Image.open(SRC_IMAGE)
    Path(OUT_H).write_text(build_header(), encoding="utf-8")
    Path(OUT_C).write_text(build_source(base_img), encoding="utf-8")
    print(f"Generated {OUT_H} and {OUT_C}")

if __name__ == "__main__":
    main()
