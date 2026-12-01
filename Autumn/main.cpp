// ============================================================
//  Autumn Ray Tracer - Part 4「平らな落ち葉」
//
//  秋のシーン: 柿・栗・どんぐり・ビー玉・水滴・紅葉
//  Part 4 の追加: 球ではなく、本物の形をした平らな葉っぱ（leaf.h）
//
//  ファイルの役割:
//    vec3.h / ray.h      … 基本の部品（ベクトル、レイ）
//    hittable.h          … 「当たる物」の共通ルール
//    sphere.h            … 球
//    leaf.h              … 平らな葉っぱ（もみじ・いちょう）← Part 4 で追加
//    hittable_list.h     … 物体のリスト（一番手前の当たりを返す）
//    material.h          … 素材（拡散・金属・ガラス）
//    camera.h            … レイを飛ばして画像を作る
//    display.h           … 画像をウィンドウに表示する
//
//  このファイルの流れ:
//    1. 素材を作る
//    2. 物を置く（柿・栗・ビー玉・水滴）
//    3. 葉っぱを置く（地面・空中・奥の紅葉）
//    4. カメラを設定する
//    5. カメラの手前に演出用の葉を置く
//    6. 撮影して表示
// ============================================================
#include <memory>   // std::make_shared, std::shared_ptr
#include <random>   // 葉っぱをランダムに置くための乱数
#include <cmath>    // std::sqrt
#include <chrono>   // 描画時間を測る
#include <iostream> // std::cout
#include "hittable_list.h"
#include "sphere.h"
#include "material.h"
#include "leaf.h"
#include "bvh.h"     // ← BVH: 速くするための箱の木
#include "camera.h"
#include "display.h"

int main()
{
    // ============================================================
    //  1. 素材を作る
    //  素材は先に作って、あとで物に渡す
    //  shared_ptr なので、同じ素材を何個の物で使ってもコピーされない
    // ============================================================
    // lambertian = ざらざらした面（光をランダムな方向に跳ね返す）
    auto ground = std::make_shared<lambertian>(vec3(0.42f, 0.27f, 0.15f));     // 地面: 茶色
    auto persimmon = std::make_shared<lambertian>(vec3(0.95f, 0.38f, 0.06f));  // 柿: オレンジ
    auto calyx = std::make_shared<lambertian>(vec3(0.12f, 0.22f, 0.08f));      // 柿のヘタ: 緑
    // metal = 金属（鏡のように反射）。2つ目の数字 fuzz: 0 = 鏡、1 = すりガラス風
    auto chestnut = std::make_shared<metal>(vec3(0.45f, 0.22f, 0.10f), 0.25f); // 栗: つやつや
    auto acorn = std::make_shared<metal>(vec3(0.55f, 0.35f, 0.15f), 0.35f);    // どんぐり: 少しつや
    auto acornCap = std::make_shared<lambertian>(vec3(0.30f, 0.22f, 0.12f));   // どんぐりの帽子
    // dielectric = 透明な物（屈折する）。数字は屈折率: 水 1.33、ガラス 1.5、ダイヤ 2.4
    auto water = std::make_shared<dielectric>(1.33f);   // 水滴
    auto glass = std::make_shared<dielectric>(2.4f);    // ビー玉（ダイヤくらい強く曲げる）

    // シーンの物を全部入れるリスト
    hittable_list world;

    // ============================================================
    //  2. 物を置く
    // ============================================================
    // ---- 地面 ----
    // 半径 1000 の巨大な球。中心が y = -1000 なので、一番上がちょうど y = 0
    // → 物は「y = 半径」に置けば、地面にぴったり乗る
    world.add(std::make_shared<sphere>(vec3(0.0f, -1000.0f, 0.0f), 1000.0f, ground));

    // ---- 柿・栗・どんぐり ----
    vec3 bigP(-0.15f, 0.42f, 0.0f);   // 大きい柿の中心（あとでピントと水滴に使うので変数にする）
    world.add(std::make_shared<sphere>(bigP, 0.42f, persimmon));                          // 大きい柿
    world.add(std::make_shared<sphere>(vec3(-0.15f, 0.83f, 0.0f), 0.08f, calyx));         // そのヘタ
    world.add(std::make_shared<sphere>(vec3(-1.0f, 0.32f, -0.7f), 0.32f, persimmon));     // 奥の小さい柿
    world.add(std::make_shared<sphere>(vec3(-1.0f, 0.63f, -0.7f), 0.06f, calyx));         // そのヘタ
    world.add(std::make_shared<sphere>(vec3(0.75f, 0.22f, 0.35f), 0.22f, chestnut));      // 栗
    world.add(std::make_shared<sphere>(vec3(1.25f, 0.13f, -0.35f), 0.13f, acorn));        // どんぐり
    world.add(std::make_shared<sphere>(vec3(1.25f, 0.24f, -0.35f), 0.10f, acornCap));     // どんぐりの帽子
    world.add(std::make_shared<sphere>(vec3(0.35f, 0.12f, 0.95f), 0.12f, glass));         // 大きいビー玉
    // ※ ヘタや帽子は本体と重なっているが、リストが「一番手前」を選ぶので自然に見える

    // ---- 小さいビー玉 ----
    // y = 半径 にしておけば、m.y() を半径としても使える（浮かない・沈まない）
    vec3 marbles[] = {
        vec3(-0.55f, 0.05f,  0.55f),   // 柿の手前、左
        vec3(0.20f, 0.035f, 0.40f),   // 柿と大きいビー玉の間
        vec3(1.05f, 0.04f,  0.75f),   // 栗の手前、右
        vec3(-0.35f, 0.06f,  1.35f),   // 一番手前（ピントの前で少しぼける）
        vec3(-1.45f, 0.05f, -0.20f),   // 左端
        vec3(0.90f, 0.045f, -0.90f),  // 奥、どんぐりの後ろ
    };
    for (const auto& m : marbles)   // const auto& = コピーせずに1つずつ読む（C# の foreach と同じ）
        world.add(std::make_shared<sphere>(m, m.y(), glass));   // 半径 = y

    // ---- 柿の表面の水滴 ----
    // 位置 = 柿の中心 + 向き × (柿の半径 + 少し)
    // 「少し」を水滴の半径より小さくすると、水滴が柿の皮に少しめり込んで、くっついて見える
    vec3 dropDirs[] = { vec3(0.35f, 0.55f, 0.75f), vec3(0.65f, 0.15f, 0.75f), vec3(0.10f, 0.05f, 1.0f) };
    float dropR[] = { 0.04f, 0.03f, 0.035f };   // 水滴の半径
    for (int i = 0; i < 3; i++)
        world.add(std::make_shared<sphere>(
            bigP + (0.42f + dropR[i] * 0.4f) * unit_vector(dropDirs[i]), dropR[i], water));

    // ============================================================
    //  3. 葉っぱを置く
    // ============================================================
    // 乱数: 7 は「種」。同じ種なら毎回同じ配置になる（描き直しても絵が変わらない）
    std::mt19937 rng(7);
    std::uniform_real_distribution<float> rnd(0.0f, 1.0f);   // rnd(rng) で 0〜1 の数が出る

    // ---- 奥の紅葉（球）用の色 ----
    std::shared_ptr<material> leafMats[] = {
        std::make_shared<lambertian>(vec3(0.85f, 0.12f, 0.05f)),   // 赤
        std::make_shared<lambertian>(vec3(0.95f, 0.45f, 0.05f)),   // オレンジ
        std::make_shared<lambertian>(vec3(0.90f, 0.70f, 0.10f)),   // 黄色
        std::make_shared<lambertian>(vec3(0.60f, 0.15f, 0.05f)) }; // 茶色っぽい赤
    // 配列の数を自動で数える（配列全体のバイト数 ÷ 1個のバイト数）
    // → 色を足したり減らしたりしても、数字を書き直さなくていい（Part 2 のバグ対策）
    const int numMats = int(sizeof(leafMats) / sizeof(leafMats[0]));

    // ---- 平らな落ち葉（もみじ・いちょう）用の色 ----
    std::shared_ptr<material> momijiMats[] = {
        std::make_shared<lambertian>(vec3(0.80f, 0.08f, 0.04f)),    // 赤
        std::make_shared<lambertian>(vec3(0.92f, 0.30f, 0.04f)),    // 朱色
        std::make_shared<lambertian>(vec3(0.55f, 0.10f, 0.05f)) };  // 深い赤
    auto ichouMat = std::make_shared<lambertian>(vec3(0.95f, 0.75f, 0.12f));   // いちょうの黄色
    const int numMomiji = int(sizeof(momijiMats) / sizeof(momijiMats[0]));

    // ---- 物の真下には葉を置かない ----
    // 中心の x, z と、y には「半径」を入れておく（vec3 を3つの数字の入れ物として使い回し）
    vec3 avoid[] = { vec3(-0.15f, 0.42f, 0.0f), vec3(-1.0f, 0.32f, -0.7f), vec3(0.75f, 0.22f, 0.35f),
                     vec3(1.25f, 0.13f, -0.35f), vec3(0.35f, 0.12f, 0.95f) };   // y = 半径

    // ---- 地面の落ち葉 ----
    for (int i = 0; i < 450; i++) {
        // ランダムな場所と大きさ
        float x = -3.0f + 6.0f * rnd(rng);       // 左右: -3〜3
        float z = -3.0f + 4.8f * rnd(rng);       // 奥行き: -3〜1.8
        float size = 0.08f + 0.07f * rnd(rng);   // 大きさ: 0.08〜0.15

        // 物に近すぎたら、この葉はスキップ（上から見た 2D の距離で判定）
        bool clash = false;
        for (const auto& o : avoid) {
            float dx = x - o.x(), dz = z - o.z();
            if (std::sqrt(dx * dx + dz * dz) < o.y() * 0.9f + size) clash = true;
        }
        if (clash) continue;   // continue = 残りを飛ばして、次の i へ

        // 法線（葉の面の向き）: ほぼ真上 (0, 1, 0) を、少しだけ傾ける
        // 完全に平らだとシールを貼ったように見えるので、x と z を ±0.125 ずらす
        vec3 normal(0.25f * (rnd(rng) - 0.5f), 1.0f, 0.25f * (rnd(rng) - 0.5f));
        float angle = 6.2832f * rnd(rng);   // 面の中での回転: 0〜360°（6.2832 = 2π ラジアン）

        // 高さを少しずつずらす（0.003〜0.0125）
        // 同じ高さで葉が重なると、どちらが手前か計算誤差で決まり、ザラザラになる（Zファイティング）
        float y = 0.003f + 0.0005f * float(i % 20);

        bool isIchou = rnd(rng) < 0.3f;   // 0〜1 の乱数が 0.3 より小さい → 3割の確率でいちょう
        // 条件 ? A : B = 「条件が true なら A、false なら B」（if の短い書き方）
        world.add(std::make_shared<leaf>(vec3(x, y, z), normal, angle, size,
            isIchou ? leaf_shape::ichou : leaf_shape::momiji,
            isIchou ? ichouMat : momijiMats[i % numMomiji]));   // i % 3 で 3色を順番に使う
    }

    // ---- 舞い落ちる葉（空中）----
    for (int i = 0; i < 40; i++) {
        float x = -2.0f + 4.0f * rnd(rng);   // 左右: -2〜2
        float y = 0.5f + 1.4f * rnd(rng);    // 高さ: 0.5〜1.9
        float z = -2.5f + 3.5f * rnd(rng);   // 奥行き: -2.5〜1
        vec3 normal = random_unit_vector();  // 向きは完全にバラバラ → くるくる舞っているように見える
        float size = 0.10f + 0.06f * rnd(rng);   // 0.10〜0.16
        bool isIchou = rnd(rng) < 0.25f;         // 4枚に1枚はいちょう
        world.add(std::make_shared<leaf>(vec3(x, y, z), normal, 6.2832f * rnd(rng), size,
            isIchou ? leaf_shape::ichou : leaf_shape::momiji,
            isIchou ? ichouMat : momijiMats[i % numMomiji]));
    }
    // ※ 葉っぱは表と裏がないので、どちらから見ても正しく描かれる（leaf.h の set_face_normal）

    // ---- 奥の紅葉（ぼけて見える）----
    // 遠くて大きくぼけるので、平らな葉にしなくても球で十分（そのほうが速い）
    for (int i = 0; i < 320; i++) {
        float x = -12.0f + 24.0f * rnd(rng);   // 左右: 広く -12〜12
        float y = 1.8f + 3.2f * rnd(rng);      // 高さ: 1.8〜5（木の枝の高さ）
        float z = -10.0f - 5.0f * rnd(rng);    // 奥行き: -10〜-15（ずっと奥）
        float r = 0.2f + 0.35f * rnd(rng);     // 半径: 0.2〜0.55
        world.add(std::make_shared<sphere>(vec3(x, y, z), r, leafMats[i % numMats]));
    }

    // ============================================================
    //  4. カメラを設定する
    // ============================================================
    camera cam;
    cam.look_from = vec3(0.6f, 0.9f, 3.2f);    // カメラの位置: 少し右、少し高い所から
    cam.look_at = vec3(-0.1f, 0.35f, 0.0f);    // 見ている点: 大きい柿のあたり
    cam.vfov = 32.0f;                          // 縦の画角: 32°（普通のカメラのレンズくらい）
    cam.aperture = 0.12f;                      // レンズの大きさ: 大きいほどぼける
    // ピント: カメラから大きい柿までの距離（.length() = ベクトルの長さ ≈ 3.3）
    vec3 marbleCenter(0.35f, 0.12f, 0.95f);
    //cam.focus_dist = (cam.look_from - marbleCenter).length();   // ビー玉にピントを合わせたいとき
    cam.focus_dist = (cam.look_from - bigP).length();

    // ============================================================
    //  5. カメラのすぐ前を舞う葉（演出用）
    // ============================================================
    // 「画面の右上に葉を出したい」とき、3D の座標を直接考えるのは難しい
    // → カメラから見た「前・右・上」の向きを作って、それで場所を決める
    //   （camera.h の w, u, v と同じ考え方。Unity の Transform.forward / right / up と同じ）
    vec3 fwd = unit_vector(cam.look_at - cam.look_from);   // 前: カメラ → 見ている点
    vec3 right = unit_vector(cross(fwd, cam.vup));         // 右: 前 × 上 = 右
    vec3 up = cross(right, fwd);                           // 上: 右 × 前 = カメラにとっての上

    // ラムダ式: main の中で使える小さな関数（C# のラムダと同じ）
    // [&] = 外の変数（cam, fwd, right, up）をそのまま使えるようにする
    // カメラから dist 進んで、右に side、上に lift 動いた場所を返す
    auto inFront = [&](float dist, float side, float lift) {
        return cam.look_from + dist * fwd + side * right + lift * up;
        };

    // 法線 = -fwd（カメラの方を向く）+ 少し傾き → 葉の形がきれいに見える
    // ピントの距離（約 3.3）より近いほど、大きくぼける

    // 1枚目: 右上、近い（1.8）→ 大きく、ぼける
    world.add(std::make_shared<leaf>(inFront(1.8f, 0.62f, 0.30f),
        -fwd + vec3(0.3f, 0.4f, 0.0f), 0.6f, 0.20f, leaf_shape::momiji, momijiMats[0]));
    // 2枚目: 左下、近い（2.2）→ 少しぼける
    world.add(std::make_shared<leaf>(inFront(2.2f, -0.85f, -0.20f),
        -fwd + vec3(-0.4f, 0.2f, 0.3f), -0.9f, 0.17f, leaf_shape::momiji, momijiMats[1]));
    // 3枚目: 柿の右上、ピントの距離 → くっきり
    world.add(std::make_shared<leaf>(inFront(cam.focus_dist - 0.1f, 0.75f, 0.45f),
        -fwd + vec3(0.2f, -0.3f, 0.1f), 2.2f, 0.11f, leaf_shape::ichou, ichouMat));

    // ============================================================
    //  6. 撮影して表示
    // ============================================================
    // BVH なし: 1本のレイが約 800 個を全部調べる → 数分
    // BVH あり: 箱に当たらなければ中身をまとめてスキップ → 数十回の箱チェックで済む
    // ---- BVH を作る（← 追加）----
    // world の物体から「箱の木」を1回だけ作る（一瞬で終わる）
    // カメラには world の代わりに bvh を渡す。描画結果は全く同じ
    bvh_node bvh(world.objects);

    auto t0 = std::chrono::steady_clock::now();       // 開始時刻
    std::vector<vec3> image = cam.render(bvh);        // ← world を bvh に変えるだけ
    auto t1 = std::chrono::steady_clock::now();       // 終了時刻
    std::cout << "objects: " << world.objects.size() << "  time: "
        << std::chrono::duration<double>(t1 - t0).count() << " s\n";

    show_image("Autumn Ray Tracer - Part 4", image, cam.width, cam.height);
    return 0;
}
