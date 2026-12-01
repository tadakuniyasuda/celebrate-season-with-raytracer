// ============================================================
//  camera.h

//  Part 3+: 位置と向きを決められるカメラ + 被写界深度（ぼけ）
// 
// ============================================================
#pragma once
#include <cmath>        // std::tan, std::sqrt
#include <iostream>     // std::clog 
#include <vector>       // std::vector 
#include "hittable.h"
#include "material.h"

class camera {
public:
    int width = 400 *2;                // 画像の横のピクセル数
    int height = 225 * 2;               // 画像の縦のピクセル数 16:9
    int samples_per_pixel = 1000;    // 1ピクセルあたりのレイの数
    int max_depth = 12;             // レイが跳ね返る回数の上限

    vec3 look_from = vec3(0.0f, 0.0f, 0.0f);   // カメラの位置
    vec3 look_at = vec3(0.0f, 0.0f, -1.0f);  // 見ている点
    vec3 vup = vec3(0.0f, 1.0f, 0.0f);   // 上の方向

    //  === レンズの設定 === 
    float vfov = 90.0f;                        // 縦の画角（度）
                                                // 大きい　広角 (たくさん映る)
                                                // 小さい　望遠(ズーム/背景が近くに見える)
    float aperture = 0.0f;                     // レンズの大きさ（0 = ぼけなし）
    float focus_dist = 1.0f;                   // ピントが合う距離 (ピンとが合う距離)

    vec3 sky_horizon = vec3(1.0f, 0.68f, 0.38f);    // 暖かい夕方（地平線に）
    vec3 sky_top = vec3(0.55f, 0.60f, 0.85f);       // 青
    // ---------------------------------------------------------------------------------------
    // render : シーン全体を撮影して画像を返す
    // const hittable& world = シーン　
    // ---------------------------------------------------------------------------------------

    std::vector<vec3> render(const hittable& world) const
    {
        // ---- 画角から窓の大きさを決める ----
        // カメラの前、focus_dist の距離に窓があり、その窓を通してレイを飛ばす

        // 直角三角形(tan(Θ/2) = 窓の半分の高さ / 距離
        float theta = vfov * 3.14159265f / 180.0f;  // 度 -> ラジアン
        float h = std::tan(theta / 2.0f);           // 距離 1の時の窓の半分の高さ
        float viewport_height = 2.0f * h * focus_dist;
        float viewport_width = viewport_height * float(width) / float(height);  // 画像と同じ縦横比

        // ---- カメラの向き（3本の軸）----
        // 外積(cross(a,b) = aとbの両方に垂直な向き)
        // 
        vec3 w = unit_vector(look_from - look_at);   // 後ろ向き
        vec3 u = unit_vector(cross(vup, w));         // 右
        vec3 v = cross(w, u);                        // 上

        // 窓の位置を空間の中に置く
        vec3 horizontal = viewport_width * u;       // 窓の横幅(右向き)
        vec3 vertical = viewport_height * v;        // 窓の高さ(上向き)
        // 窓の左下の角 = カメラ位置　→ 前にfocus_dist進んで左/下に半分
        vec3 lower_left = look_from - horizontal / 2.0f - vertical / 2.0f - focus_dist * w; 

        // 全ピクセルにレイを飛ばす
        // OpenMP: 行ごとに複数のCPUコアで同時に計算する
        // schedule(dynamic)= 終わったコアから次の行をもらう（重い行と軽い行の差をならす）
        std::vector<vec3> image(width * height);
#pragma omp parallel for schedule(dynamic)
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                vec3 color; // このピクセルの色の合計（vec3()は0で初期化される）

                // 1ピクセルの中で少しづつずらしたレイを何本も飛ばして平均する（アンチエイリアス）
                for (int s = 0; s < samples_per_pixel; s++) {
                    // まどの上のどこを通るか（0～1）random_float()でピクセル内をランダムに
                    float sx = (float(x) + random_float()) / float(width - 1);
                    // 画像は上から下、窓はしたから上なので、Ｙをひっくり返す
                    float sy = (float(height - 1 - y) + random_float()) / float(height - 1);

                    // ---- レンズのぼけ: レイの出発点をレンズの中で少しずらす ----
                    vec3 rd = (aperture / 2.0f) * random_in_unit_disk();    // レンズの円の中のランダムな点
                    vec3 offset = u * rd.x() + v * rd.y();                  // カメラの右・上の向きに
                    vec3 origin = look_from + offset;

                    // 出発点　→　窓の上の点へ向かうレイ
                    ray r(origin, lower_left + sx * horizontal + sy * vertical - origin);
                    // color += ray_color(r, max_depth, world);
                    vec3 c = ray_color(r, max_depth, world);
                    const float maxv = 10.0f;
                    c = vec3(std::fmin(c.x(), maxv), std::fmin(c.y(), maxv), std::fmin(c.z(), maxv));
                    color += c;
                }
                color = color / float(samples_per_pixel);
                // ガンマ（sqrtで暗い部分を持ち上げる）
                image[y * width + x] = vec3(std::sqrt(color.x()), std::sqrt(color.y()), std::sqrt(color.z()));
            }
        }
        return image;
    }

private:
    vec3 ray_color(const ray& r, int depth, const hittable& world) const
    {
        if (depth <= 0) return vec3();
        hit_record rec;
        if (world.hit(r, 0.001f, 1e30f, rec)) {
            ray scattered;              // 跳ね返った後のレイ
            vec3 attenuation;           // 跳ね返った時に残る色の割合

            //todo: このものが出す光
            vec3 emitted = rec.mat-> emitted();
            if (rec.mat->scatter(r, rec, attenuation, scattered))
            {
                return emitted + attenuation * ray_color(scattered, depth - 1, world);
            }
            return emitted;
        }
        // 空
        vec3 dir = unit_vector(r.direction());
        float t = 0.5f * (dir.y() + 1.0f);
        return (1.0f - t) * sky_horizon + t * sky_top;
    }
};
