// ============================================================
//  leaf.h
//  Part 4: 平らな葉っぱ（もみじ・いちょう・かつら）
//
//  考え方（クッキーの型抜き）:
//    1. 葉っぱは、空間に浮かぶ「無限に広い紙」の上にある
//       → まず、レイがその紙のどこに当たるかを求める
//    2. 当たった点を、葉っぱの上の 2D 座標 (x, y) に直す
//       x = 葉の右へどれだけ、y = 葉の先端へどれだけ
//    3. その (x, y) が葉っぱの形（クッキーの型）の内側なら「当たり」
//       外側なら「はずれ」→ レイは紙を素通りする
//
//  形は数式だけで決めるので、テクスチャも三角形も 3D モデルもいらない
// ============================================================
#pragma once
#include <cmath>    // std::sqrt, std::atan2, std::cos, std::sin, std::fabs
#include <memory>   // std::shared_ptr
#include "hittable.h"

// 葉っぱの種類
// enum class = 名前付きの選択肢（C# の enum と同じ）
enum class leaf_shape {
    momiji,   // もみじ: 7つの尖った葉先
    ichou,    // いちょう: 扇形
    katsura,   // かつら: ハート形（練習で追加）
    snowflake
};

// hittable を継承 → sphere と同じように world.add() できる
class leaf : public hittable {
public:
    // ------------------------------------------------------------
    //  コンストラクタ
    //  center : 葉っぱの中心（葉柄の付け根あたり）
    //  normal : 葉の面の向き（法線）。(0, 1, 0) なら地面に平らに置かれる
    //  angle  : 面の中での回転（ラジアン）。0〜6.28 で一周
    //  size   : 大きさ（中心から先端まで）
    //  shape  : もみじ / いちょう / かつら
    //  mat    : 素材（色）
    // ------------------------------------------------------------
    leaf(const vec3& center, const vec3& normal, float angle, float size,
        leaf_shape shape, std::shared_ptr<material> mat)
        : center(center), n(unit_vector(normal)), size(size), shape(shape), mat(mat)
    {
        // ---- 葉っぱの上の 2D の軸 (ax, ay) を作る ----
        // どちらも法線 n に垂直 = 葉の面の上にある向き
        // カメラの u, v と同じ考え方: 外積（cross）で垂直な向きを作る
        //
        // cross には「法線と平行でない」もう1本のベクトルが必要
        // ふつうは x 方向 (1,0,0) を使う。法線がほぼ x 向きのときだけ y 方向 (0,1,0) を使う
        // （平行なベクトル同士の外積は 0 になってしまうため）
        vec3 helper = std::fabs(n.x()) > 0.9f ? vec3(0, 1, 0) : vec3(1, 0, 0);
        vec3 a0 = unit_vector(cross(helper, n));   // 面の上の向き 1
        vec3 b0 = cross(n, a0);                    // 面の上の向き 2（a0 と直角）

        // angle だけ回転させる
        // cos と sin で a0 と b0 を混ぜると、面の上でくるっと回る
        // （2D の回転の式と同じ。これがないと全部の葉が同じ向きになる）
        ax = std::cos(angle) * a0 + std::sin(angle) * b0;   // 葉の横方向（右）
        ay = cross(n, ax);                                  // 葉の縦方向（先端の向き）
    }

    // ------------------------------------------------------------
    //  hit: レイがこの葉っぱに当たるか？
    //  当たったら rec に情報を書いて true を返す
    // ------------------------------------------------------------
    bool hit(const ray& r, float t_min, float t_max, hit_record& rec) const override
    {
        // ==== 1. レイと平面（無限に広い紙）の交点 ====
        // 平面の上の点 p は「中心から p への向き」が法線と直角
        //   → dot(p - center, n) = 0
        // レイの点 p = 始点 + t × 方向 を入れて、t について解くと:
        //   t = dot(center - 始点, n) / dot(方向, n)
        // 球は 2次方程式 + 平方根が必要だったが、平面は割り算 1回だけ
        float denom = dot(r.direction(), n);
        if (std::fabs(denom) < 1e-8f) return false;   // 0 に近い = レイが紙と平行（真横から見ている）→ 当たらない
        float t = dot(center - r.origin(), n) / denom;

        // 当たりは t_min と t_max の「間」だけ有効
        // t_min より小さい = 後ろ側 or 自分の表面ギリギリ
        // t_max より大きい = もっと手前に別の物がある
        // ※ ここを t <= t_max と書くと、全部の当たりを捨ててしまう（Part 4 で実際にやったバグ）
        if (t <= t_min || t >= t_max) return false;

        // ==== 2. 当たった点を、葉っぱの 2D 座標に直す ====
        vec3 p = r.at(t);         // 紙の上の当たった点（3D）
        vec3 d = p - center;      // 葉の中心からの向き
        // dot(d, 軸) = その軸の方向にどれだけ進んでいるか（地図の目盛りを読むのと同じ）
        // size で割る → 大きさに関係なく、先端がだいたい 1 になる座標になる
        // （Unity の transform.InverseTransformPoint を手で書いているのと同じ）
        float x = dot(d, ax) / size;   // 右へどれだけ
        float y = dot(d, ay) / size;   // 先端へどれだけ

        // ==== 3. 形（クッキーの型）の内側か？ ====
        if (!inside(x, y)) return false;   // 外側 → 紙のこの部分は「ない」ので素通り

        // ---- 当たり: 情報を記録する ----
        rec.t = t;
        rec.p = p;
        // 葉っぱは表も裏もある薄い物
        // set_face_normal が、レイが来た側に法線を向けてくれる
        // → 空中でくるくる回る葉も、どちら側から見ても正しく光が当たる
        rec.set_face_normal(r, n);
        rec.mat = mat;
        return true;
    }

    // ← BVH で追加: 葉っぱを包む箱
    // 葉の形はどれも中心から size × 1.1 くらいの円の中に収まる
    // → どんなに傾いていても、中心 ± (size × 1.15) の立方体には必ず入る
    //   （少し大きめでも正しく動く。小さすぎると葉が欠けるので注意）
    aabb bounding_box() const override {
        float s = size * 1.15f;
        vec3 sv(s, s, s);
        return aabb(center - sv, center + sv);
    }

private:
    vec3 center;    // 葉の中心
    vec3 n;         // 法線（面の向き、長さ 1）
    vec3 ax, ay;    // 葉の上の 2D の軸（横、縦）
    float size;     // 大きさ
    leaf_shape shape;
    std::shared_ptr<material> mat;

    // ------------------------------------------------------------
    //  inside: 2D の点 (x, y) が葉っぱの形の内側か？
    //  座標: 中心が (0, 0)、先端が上 (0, 1) くらい
    //
    //  考え方: 葉の真ん中に立って、ぐるっと見回す
    //    ・「この方向には、葉っぱがここまである」（edge）を決める
    //    ・点がそれより近ければ内側、遠ければ外側
    // ------------------------------------------------------------
    bool inside(float x, float y) const
    {
        bool hasStem = shape == leaf_shape::momiji || shape == leaf_shape::ichou || shape == leaf_shape::katsura;
        // ---- 葉柄（軸）: 中心から下に伸びる細い棒 ----
        // y が 0 〜 -0.45（下側）で、x の幅が ±0.025 以内なら葉柄
        if (hasStem && y < 0.0f && y > -0.45f && std::fabs(x) < 0.025f) return true;


        // ---- 極座標: (x, y) を「距離」と「方向」に言い換える ----
        float r = std::sqrt(x * x + y * y);   // 中心からの距離
        float a = std::atan2(x, y);           // 方向（角度）: 0 = 真上（先端）, 右が +, 左が -, ±π = 真下
        // ※ atan2(y, x) ではなく atan2(x, y) にしているのは、「真上 = 0」にしたいから

        if (shape == leaf_shape::momiji) {
            // ==== もみじ: 7つの尖った葉先（イロハモミジ風）====
            // 手のひらを広げた形をイメージ:
            //   指先の方向 → 遠くまで葉がある（長い）
            //   指と指の間 → すぐ葉が終わる（短い = 切れ込み）

            // 7本の「指」の向き（ラジアン、0 = 真上、±1.85 ≈ ±106° = 斜め下）
            const float dirs[] = { 0.0f, 0.6f, -0.6f, 1.2f, -1.2f, 1.85f, -1.85f };
            // 7本の「指」の長さ（真ん中が一番長く、下の2本は短い）
            const float lens[] = { 1.0f, 0.95f, 0.95f, 0.8f, 0.8f, 0.5f, 0.5f };

            float edge = 0.32f;   // 指がない方向の長さ（切れ込みの一番奥）
            for (int i = 0; i < 7; i++) {
                // k = この方向が、i 番目の指にどれだけ近いか
                //   指のちょうど真ん中で 1、0.42 ラジアン（約 24°）離れると 0
                //   直線的に減る → 指先が尖る（sqrt(k) にすると丸くなる）
                float k = 1.0f - std::fabs(a - dirs[i]) / 0.42f;
                // 指に近いほど、0.32 から指の長さまで伸ばす
                // fmax = 大きい方。隣の指と重なる所は、長い方を使う
                if (k > 0.0f) edge = std::fmax(edge, 0.32f + (lens[i] - 0.32f) * k);
            }
            // ふちのギザギザ: 一周で 70回、±3% だけ波打たせる
            edge *= 1.0f + 0.03f * std::cos(a * 70.0f);

            return r < edge;   // 端より近い → 葉っぱの内側
        }
        else if (shape == leaf_shape::ichou) {
            // ==== いちょう: 扇形 ====
            // 上向きに ±65°（1.13 ラジアン）開いた扇
            if (std::fabs(a) > 1.13f) return false;              // 扇の外（横や下）
            if (r < 0.12f) return true;                           // 根元（扇の要）
            if (std::fabs(a) < 0.06f && r > 0.7f) return false;  // てっぺん真ん中の小さな切れ込み
            // 上の縁: 半径 0.92 を基本に、一周 18回の波で ±0.04 波打たせる
            float edge = 0.92f + 0.04f * std::cos(a * 18.0f);
            return r < edge;
        }
        else if (shape == leaf_shape::snowflake) {
            const float sector = 6.2832f / 6.0f;   // 60°
            float af = std::fmod(a + sector * 0.5f + 100.0f * sector, sector) - sector * 0.5f;
            float along = r * std::cos(af);
            float side = std::fabs(r * std::sin(af));
            if (r < 0.16f) return true;
            if (along < 1.0f && side < 0.055f) return true;
            const float bases[] = { 0.45f, 0.7f };
            const float lens[] = { 0.32f, 0.22f };
            for (int i = 0; i < 2; i++) {
                float px = along - bases[i], py = side;
                float bl = px * 0.5f + py * 0.866f;
                float bs = std::fabs(-px * 0.866f + py * 0.5f);
                if (bl > 0.0f && bl < lens[i] && bs < 0.045f) return true;
            }
            return false;
        }
        else {
            // ==== かつら: ハート形（練習で追加）====
            // ハートの有名な式: (x² + y² - 1)³ - x² y³ < 0 ならハートの内側
            // 1.45 で少し小さく、-0.35 で少し上にずらして、葉柄とつながるように調整
            float hx = x * 1.45f, hy = y * 1.45f - 0.35f;
            float q = hx * hx + hy * hy - 1.0f;
            return q * q * q - hx * hx * hy * hy * hy < 0.0f;
        }
    }
};
