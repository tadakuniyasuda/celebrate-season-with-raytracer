// ============================================================
//  Christmas Ray Tracer - Week 1「夜の光」
//  新しく使うもの: 光る素材（diffuse_light）、夜空の色、ブルーム
//  復習: 被写界深度（ぼけ）、金属・ガラス、BVH、平らな形（雪の結晶）
// ============================================================
#include <memory>
#include <random>
#include <cmath>
#include <chrono>
#include <iostream>
#include "hittable_list.h"
#include "sphere.h"
#include "leaf.h"
#include "material.h"
#include "bvh.h"
#include "camera.h"
#include "bloom.h"
#include "display.h"

int main()
{
    std::mt19937 rng(12);
    std::uniform_real_distribution<float> rnd(0.0f, 1.0f);
    hittable_list world;

    // ---- 素材 ----
    auto snow = std::make_shared<lambertian>(vec3(0.85f, 0.88f, 0.95f));   // 雪: 少し青みのある白
    auto gold = std::make_shared<metal>(vec3(0.95f, 0.72f, 0.30f), 0.08f);
    auto red = std::make_shared<metal>(vec3(0.80f, 0.06f, 0.07f), 0.12f);
    auto glass = std::make_shared<dielectric>(1.5f);
    // 光る素材: 1.0 より大きい = まぶしい
    auto warm = std::make_shared<diffuse_light>(vec3(6.0f, 4.2f, 2.0f));   // 暖かい白
    std::shared_ptr<material> bulbs[] = {
        std::make_shared<diffuse_light>(vec3(6.0f, 4.2f, 2.0f)),    // 暖かい白
        std::make_shared<diffuse_light>(vec3(6.0f, 3.4f, 1.0f)),    // 金色
        std::make_shared<diffuse_light>(vec3(6.0f, 1.2f, 1.0f)),    // 赤
        std::make_shared<diffuse_light>(vec3(1.2f, 2.6f, 7.0f)) };  // 青
    std::shared_ptr<material> flakeMats[] = {
        std::make_shared<diffuse_light>(vec3(2.2f, 2.8f, 4.2f)),
        std::make_shared<diffuse_light>(vec3(1.2f, 1.5f, 2.2f)),
        std::make_shared<diffuse_light>(vec3(4.0f, 4.3f, 5.0f)) };

    // ---- 雪の地面と丘 ----
    world.add(std::make_shared<sphere>(vec3(0.0f, -1000.0f, 0.0f), 1000.0f, snow));
    world.add(std::make_shared<sphere>(vec3(-5.0f, -2.6f, -9.0f), 3.6f, snow));
    world.add(std::make_shared<sphere>(vec3(5.5f, -3.0f, -11.0f), 4.2f, snow));

    // ---- 主役: 雪の上の光る玉（ランタンのイメージ）----
    world.add(std::make_shared<sphere>(vec3(0.0f, 0.30f, 0.0f), 0.30f, warm));
    // 光を映すオーナメント（金属・ガラス）: 光る玉がないと何も映らない
    world.add(std::make_shared<sphere>(vec3(-0.75f, 0.20f, 0.30f), 0.20f, gold));
    world.add(std::make_shared<sphere>(vec3(0.70f, 0.18f, 0.35f), 0.18f, red));
    world.add(std::make_shared<sphere>(vec3(0.25f, 0.12f, 0.80f), 0.12f, glass));
    // 小さい電球を雪の上に散らす
    for (int i = 0; i < 25; i++) {
        float x = -2.5f + 5.0f * rnd(rng), z = -2.0f + 3.0f * rnd(rng);
        world.add(std::make_shared<sphere>(vec3(x, 0.04f, z), 0.04f, bulbs[i % 4]));
    }

    // ---- 背景の光（ぼけて丸くなる）----
    for (int i = 0; i < 55; i++) {
        vec3 p(-7.0f + 14.0f * rnd(rng), 0.4f + 1.6f * rnd(rng), -6.0f - 7.0f * rnd(rng));
        world.add(std::make_shared<sphere>(p, 0.05f, bulbs[i % 4]));
    }

    // ---- 光る雪の結晶 ----
    for (int i = 0; i < 300; i++) {
        vec3 p(-3.8f + 7.6f * rnd(rng), 0.15f + 3.0f * rnd(rng), -3.5f + 6.0f * rnd(rng));
        float size = 0.035f + 0.045f * rnd(rng);
        world.add(std::make_shared<leaf>(p, random_unit_vector(), 6.2832f * rnd(rng), size,
            leaf_shape::snowflake, flakeMats[i % 3]));
    }

    // ---- カメラ ----
    camera cam;
    cam.look_from = vec3(0.0f, 0.9f, 4.5f);
    cam.look_at = vec3(0.0f, 0.5f, 0.0f);
    cam.vfov = 38.0f;
    cam.aperture = 0.12f;
    cam.focus_dist = (cam.look_from - vec3(0.0f, 0.3f, 0.0f)).length();   // 光る玉にピント
    cam.max_depth = 10;
    cam.sky_horizon = vec3(0.17f, 0.19f, 0.40f);   // ブルーアワーの空
    cam.sky_top = vec3(0.02f, 0.03f, 0.09f);

    // ---- 撮影 → ブルーム → 表示 ----
    bvh_node bvh(world.objects);
    auto t0 = std::chrono::steady_clock::now();
    std::vector<vec3> image = cam.render(bvh);
    auto t1 = std::chrono::steady_clock::now();
    apply_bloom(image, cam.width, cam.height, 1.0f, 6.0f, 0.6f);
    std::cout << "objects: " << world.objects.size() << "  time: "
        << std::chrono::duration<double>(t1 - t0).count() << " s\n";
    show_image("Christmas Ray Tracer - Week 1", image, cam.width, cam.height);
    return 0;
};


