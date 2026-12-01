// ============================================================
//  vec3.h
//  3つの数字 (x, y, z) をまとめた「ベクトル」クラス
//  同じクラスを、使い方によって 3通りに使い分けている:
//    ・位置   … 空間の中の点（例: 球の中心）
//    ・方向   … レイの向き、法線（面の向き）
//    ・色     … (r, g, b) = 赤・緑・青、それぞれ 0〜1
// ============================================================
#pragma once
#include <cmath>   // std::sqrt
#include <random>  // 乱数

class vec3 {
public:
    float e[3];   // 中身は float 3つだけ

    // デフォルトコンストラクタ: (0, 0, 0) で初期化する
    // ※本のバージョンは初期化しないので中身がゴミ値になる。
    //   0 にしておくと「何もない = 黒」「光らない = vec3()」と書ける
    vec3() : e{ 0.0f, 0.0f, 0.0f } {}
    vec3(float x, float y, float z) : e{ x, y, z } {}

    // 同じデータを、位置として読むときは x/y/z、色として読むときは r/g/b
    float x() const { return e[0]; }
    float y() const { return e[1]; }
    float z() const { return e[2]; }
    float r() const { return e[0]; }
    float g() const { return e[1]; }
    float b() const { return e[2]; }

    // 単項マイナス: -v で向きを反転する（例: 法線を裏返す）
    // ※ 下の「a - b（2つのベクトルの引き算）」とは別物。
    //    引数の数で C++ が区別する（オーバーロード）
    vec3 operator-() const { return vec3(-e[0], -e[1], -e[2]); }

    // v += w : 自分自身に足し込む（ブラーの合計などで使う）
    vec3& operator+=(const vec3& v) {
        e[0] += v.e[0]; e[1] += v.e[1]; e[2] += v.e[2];
        return *this;
    }

    // 長さ = √(x² + y² + z²)
    float length() const {
        return std::sqrt(e[0] * e[0] + e[1] * e[1] + e[2] * e[2]);
    }
};

// ------------------------------------------------------------
//  クラスの外の演算子
//  inline が必要: このヘッダーは複数のファイルから include されるので、
//  inline がないと「同じ関数が2回定義された」というリンクエラーになる
//  const vec3& = コピーせず、読むだけの参照で受け取る
// ------------------------------------------------------------

// a + b: 足し算（位置 + 方向 = 移動した位置）
inline vec3 operator+(const vec3& a, const vec3& b) {
    return vec3(a.e[0] + b.e[0], a.e[1] + b.e[1], a.e[2] + b.e[2]);
}

// a - b: 引き算（点 - 点 = 片方からもう片方への向き）
inline vec3 operator-(const vec3& a, const vec3& b) {
    return vec3(a.e[0] - b.e[0], a.e[1] - b.e[1], a.e[2] - b.e[2]);
}

// t * v と v * t: 数字 × ベクトル（大きさを変える）
// C++ は掛け算の順番を自動で入れ替えてくれないので、両方書く
inline vec3 operator*(float t, const vec3& v) {
    return vec3(t * v.e[0], t * v.e[1], t * v.e[2]);
}
inline vec3 operator*(const vec3& v, float t) { return t * v; }

// 色 × 色: チャンネルごとの掛け算 (r×r, g×g, b×b)
// 例: 白い光 × オレンジの表面 = オレンジに見える
//     オレンジの光 × 青い表面 = ほぼ黒（青い成分の光がないため）
inline vec3 operator*(const vec3& a, const vec3& b) {
    return vec3(a.e[0] * b.e[0], a.e[1] * b.e[1], a.e[2] * b.e[2]);
}

// v / t: 数字で割る
inline vec3 operator/(const vec3& v, float t) { return (1.0f / t) * v; }

// 内積（dot）: 2つの向きがどれだけ揃っているか
// 長さ1のベクトル同士なら: 1 = 同じ向き / 0 = 直角 / -1 = 反対向き
// ライティング、影、当たり判定… ほぼ全部これで計算している
inline float dot(const vec3& a, const vec3& b) {
    return a.e[0] * b.e[0] + a.e[1] * b.e[1] + a.e[2] * b.e[2];
}

// 長さを1にする（向きだけを取り出す）
inline vec3 unit_vector(const vec3& v) { return v / v.length(); }

// ------------------------------------------------------------
//  乱数
// ------------------------------------------------------------
inline float random_float() {
    thread_local std::mt19937 gen(12345);
    thread_local std::uniform_real_distribution<float> dist(0.0f, 1.0f);
    return dist(gen);
}
inline float random_float(float min, float max) { return min + (max - min) * random_float(); }

inline vec3 random_unit_vector() {
    while (true) {
        vec3 p(random_float(-1.0f, 1.0f), random_float(-1.0f, 1.0f), random_float(-1.0f, 1.0f));
        float lensq = dot(p, p);
        if (1e-12f < lensq && lensq <= 1.0f)
            return p / std::sqrt(lensq);
    }
}

// 鏡のような反射: 法線方向の成分を反転させる
inline vec3 reflect(const vec3& v, const vec3& n) {
    return v - 2.0f * dot(v, n) * n;
}

// 屈折（スネルの法則）
// uv: 入ってくる向き（長さ1）, n: 法線（長さ1）, etai_over_etat: 屈折率の比
inline vec3 refract(const vec3& uv, const vec3& n, float etai_over_etat) {
    float cos_theta = std::fmin(dot(-uv, n), 1.0f);
    vec3 r_out_perp = etai_over_etat * (uv + cos_theta * n);                     // 面に平行な成分
    vec3 r_out_parallel = -std::sqrt(std::fabs(1.0f - dot(r_out_perp, r_out_perp))) * n; // 法線方向の成分
    return r_out_perp + r_out_parallel;
}

// 外積: 2つのベクトルの両方に垂直なベクトル（カメラの向きを作るのに使う）
inline vec3 cross(const vec3& a, const vec3& b) {
    return vec3(a.e[1] * b.e[2] - a.e[2] * b.e[1],
        a.e[2] * b.e[0] - a.e[0] * b.e[2],
        a.e[0] * b.e[1] - a.e[1] * b.e[0]);
}

// 半径1の円の中のランダムな点（レンズのぼけに使う）
inline vec3 random_in_unit_disk() {
    while (true) {
        vec3 p(random_float(-1.0f, 1.0f), random_float(-1.0f, 1.0f), 0.0f);
        if (dot(p, p) < 1.0f) return p;
    }
}
