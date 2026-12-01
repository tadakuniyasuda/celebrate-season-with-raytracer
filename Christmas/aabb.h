// ============================================================
//  aabb.h
//  AABB = Axis-Aligned Bounding Box（軸にそろった箱）
//  物体をすっぽり包む、見えない箱
//
//  なぜ箱？
//    箱にレイが当たるかどうかは、とても速く調べられる（割り算と比較だけ）
//    → 「箱に当たらなかったら、中の物にも絶対に当たらない」
//    → 中身の判定をまるごとスキップできる
//
//  Unity の Bounds（Renderer.bounds など）と同じもの
// ============================================================
#pragma once
#include <cmath>
#include "ray.h"

class aabb {
public:
    vec3 min;   // 箱の一番小さい角（左・下・奥）
    vec3 max;   // 箱の一番大きい角（右・上・手前）

    aabb() {}
    aabb(const vec3& a, const vec3& b) : min(a), max(b) {}

    // 2つの箱を両方とも包む、大きな箱を作る
    // （BVH で「子どもの箱 2つ → 親の箱」を作るときに使う）
    aabb(const aabb& a, const aabb& b)
        : min(std::fmin(a.min.x(), b.min.x()), std::fmin(a.min.y(), b.min.y()), std::fmin(a.min.z(), b.min.z())),
          max(std::fmax(a.max.x(), b.max.x()), std::fmax(a.max.y(), b.max.y()), std::fmax(a.max.z(), b.max.z())) {}

    // ------------------------------------------------------------
    //  hit: レイがこの箱を通るか？（スラブ法）
    //
    //  考え方:
    //    箱は「x の範囲」「y の範囲」「z の範囲」の3つの板（スラブ）の重なり
    //    軸ごとに、レイがその範囲に「入る t」と「出る t」を求める
    //    3軸ぜんぶ同時に範囲内にいる時間があれば → 箱を通っている
    //
    //    例: x では t = 2〜5、y では t = 3〜7、z では t = 1〜4 の間だけ範囲内
    //        → 3つが全部重なるのは t = 3〜4 → 当たり！
    //        もし重なりがなければ（入る前に出てしまう）→ はずれ
    // ------------------------------------------------------------
    bool hit(const ray& r, float t_min, float t_max) const
    {
        for (int axis = 0; axis < 3; axis++) {
            float invD = 1.0f / r.direction().e[axis];   // 割り算は遅いので、先に 1/方向 を作って掛け算にする
            float t0 = (min.e[axis] - r.origin().e[axis]) * invD;   // この軸の範囲に入る（または出る）t
            float t1 = (max.e[axis] - r.origin().e[axis]) * invD;
            if (invD < 0.0f) std::swap(t0, t1);   // レイが逆向きなら、入口と出口が入れ替わる

            // 範囲を狭めていく: 「入るのは一番遅い軸」「出るのは一番早い軸」
            if (t0 > t_min) t_min = t0;
            if (t1 < t_max) t_max = t1;
            if (t_max <= t_min) return false;   // 入る前に出てしまった → 箱に当たらない
        }
        return true;
    }

    // 一番長い辺の軸（0 = x, 1 = y, 2 = z）
    // BVH で「どの方向に半分に分けるか」を決めるのに使う
    int longest_axis() const {
        float dx = max.x() - min.x(), dy = max.y() - min.y(), dz = max.z() - min.z();
        if (dx > dy && dx > dz) return 0;
        return dy > dz ? 1 : 2;
    }
};
