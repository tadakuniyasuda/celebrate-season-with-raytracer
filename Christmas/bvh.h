// ============================================================
//  bvh.h
//  BVH = Bounding Volume Hierarchy（箱の階層）
//
//  考え方（図書館のたとえ）:
//    800冊の本から1冊を探すとき、1冊ずつ全部見るのは遅い
//    → 本棚を「左の棚 / 右の棚」に分け、さらにその中を半分、半分…と分けておく
//    → 「この棚には無い」と分かったら、その棚の本はまとめて飛ばせる
//
//  木の形:
//                 [全部を包む箱]
//                /              \
//         [左半分の箱]       [右半分の箱]
//          /      \            /      \
//       [箱]     [箱]       [箱]     [箱]
//        ...      ...        ...      ...
//      柿 栗     葉 葉      葉 ビー玉 ...   ← 一番下（葉 = leaf）に本物の物体
//
//  レイを飛ばすと:
//    箱に当たらない → その下は全部スキップ
//    箱に当たる     → 2つの子どもを調べる
//  → 800個を全部調べる代わりに、だいたい 20〜30 回の箱チェックで済む
//
//  bvh_node 自体も hittable なので、カメラからは
//  hittable_list と全く同じように使える（cam.render(bvh)）
// ============================================================
#pragma once
#include <algorithm>   // std::sort
#include <memory>
#include <vector>
#include "hittable.h"
#include "aabb.h"

class bvh_node : public hittable {
public:
    // ------------------------------------------------------------
    //  コンストラクタ: 物体のリストから木を作る（最初に1回だけ）
    //  objects : 物体の配列（コピーを受け取り、並べ替えに使う）
    //  start, end : この節が担当する範囲 [start, end)
    // ------------------------------------------------------------
    bvh_node(std::vector<std::shared_ptr<hittable>> objects)
        : bvh_node(objects, 0, objects.size()) {}

    bvh_node(std::vector<std::shared_ptr<hittable>>& objects, size_t start, size_t end)
    {
        // ---- 1. この範囲の物を全部包む箱を作る ----
        box = objects[start]->bounding_box();
        for (size_t i = start + 1; i < end; i++)
            box = aabb(box, objects[i]->bounding_box());

        size_t count = end - start;
        if (count == 1) {
            // 1個だけ → 左右どちらも同じ物（片方だけ調べれば十分）
            left = right = objects[start];
        }
        else if (count == 2) {
            // 2個 → そのまま左と右に
            left = objects[start];
            right = objects[start + 1];
        }
        else {
            // ---- 2. 一番長い方向に沿って並べ替える ----
            // 例: 横に長く広がっていれば x の小さい順（左から右へ）
            int axis = box.longest_axis();
            std::sort(objects.begin() + start, objects.begin() + end,
                [axis](const std::shared_ptr<hittable>& a, const std::shared_ptr<hittable>& b) {
                    return a->bounding_box().min.e[axis] < b->bounding_box().min.e[axis];
                });

            // ---- 3. 半分に分けて、それぞれでまた同じことをする（再帰）----
            size_t mid = start + count / 2;
            left = std::make_shared<bvh_node>(objects, start, mid);   // 前半
            right = std::make_shared<bvh_node>(objects, mid, end);    // 後半
        }
    }

    // ------------------------------------------------------------
    //  hit: レイが何かに当たるか？（一番手前を返す）
    // ------------------------------------------------------------
    bool hit(const ray& r, float t_min, float t_max, hit_record& rec) const override
    {
        // 箱に当たらない → 中身は全部スキップ（ここが速さの秘密）
        if (!box.hit(r, t_min, t_max)) return false;

        // 箱に当たった → 左と右を調べる
        bool hit_left = left->hit(r, t_min, t_max, rec);
        // 左で当たったなら、右は「それより手前」だけ調べればいい
        // （hittable_list の closest_so_far と同じ考え方）
        bool hit_right = right->hit(r, t_min, hit_left ? rec.t : t_max, rec);

        return hit_left || hit_right;
    }

    aabb bounding_box() const override { return box; }

private:
    std::shared_ptr<hittable> left;    // 左の子ども（bvh_node か、本物の物体）
    std::shared_ptr<hittable> right;   // 右の子ども
    aabb box;                          // この節の全部を包む箱
};
