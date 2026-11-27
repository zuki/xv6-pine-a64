#pragma once
#include <types.h>

typedef struct {
    const char *name;
    uint32_t width;
    uint32_t height;
    const uint32_t *pixels;
} test_image_t;

#define IMG_1080P_WIDTH  1920
#define IMG_1080P_HEIGHT 1080
extern const uint32_t g_img_1080p[1920 * 1080];

#define IMG_720P_WIDTH  1280
#define IMG_720P_HEIGHT 720
extern const uint32_t g_img_720p[1280 * 720];

#define IMG_480P_WIDE_WIDTH  854
#define IMG_480P_WIDE_HEIGHT 480
extern const uint32_t g_img_480p_wide[854 * 480];

#define IMG_480P_STD_WIDTH  640
#define IMG_480P_STD_HEIGHT 480
extern const uint32_t g_img_480p_std[640 * 480];

#define TEST_IMAGE_COUNT 4
extern const test_image_t g_test_images[TEST_IMAGE_COUNT];

const test_image_t *find_test_image(uint32_t width, uint32_t height);
