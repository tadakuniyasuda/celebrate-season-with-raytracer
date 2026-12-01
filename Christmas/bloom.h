#pragma once
#include <vector>
#include <cmath>
#include <cstdlib>
#include "vec3.h"

inline std::vector<float> gaussian_weights(float sigma)
{
    int radius = int(std::ceil(3.0f * sigma));  // sigma=12 なら 36

    // radius + 1 個: 距離 0（中心）〜 36 まで、両端を含めて 37 個
    std::vector<float> w(radius + 1);

    for (int d = 0; d <= radius; d++)
    {
        w[d] = std::exp(-(d * d) / (2.0f * sigma * sigma));
    }
    return w;
}

inline std::vector<vec3> blur_pass(const std::vector<vec3>& src,   // const& = コピーしない＆書き換えない
	int width, int height,
	const std::vector<float>& weights,
	bool horizontal)                                     // true = 横方向, false = 縦方向
{
	const int radius = int(weights.size()) - 1;
	std::vector<vec3> dst(width * height);  // 結果を入れる新しい画像

	for (int y = 0; y < height; y++)
	{
		for (int x = 0; x < width; x++)
		{
			vec3 sum;            // 色の合計（vec3() は 0 で初期化される）
			float total = 0.0f;  // 使った重みの合計

			// 中心から -radius 〜 +radius まで、周りのピクセルを見る
			for (int d = -radius; d <= radius; d++)
			{
				// 横なら x をずらす、縦なら y をずらす
				int sx = horizontal ? x + d : x;
				int sy = horizontal ? y : y + d;

				// 画像の外は飛ばす
				if (sx < 0 || sx >= width || sy < 0 || sy >= height)
				{
					continue;
				}

				// 左右対称なので、-5 も +5 も weights[5] を使う
				float w = weights[std::abs(d)];

				// 2D の (sx, sy) を 1D の配列の番号に変換: y * 幅 + x
				sum += src[sy * width + sx] * w;  // 重み*色
				total += w;  // 重みだけの合計
			}

			// 使った重みの合計で割る（＝重み付き平均）
			//  → 全体の明るさが変わらない
			//  → 画像の端で暗くならない
			dst[y * width + x] = sum / total;
		}
	}
	return dst;
}

inline void apply_bloom(std::vector<vec3>& image, int width, int height,
    float threshold, float sigma, float strength)
{
    // TODO 1: まぶしい部分だけ取り出す
    //         各チャンネル: max(色 - threshold, 0) → glow に入れる
    // TODO 2: glow を横 → 縦にぼかす（Halloween と同じ2行）
    // TODO 3: ぼかした光 × strength を image に足す

    std::vector<vec3> glow(width * height);
    for (int i = 0; i < width * height; i++) {
        const vec3& c = image[i];
        glow[i] = vec3(std::fmax(c.x() - threshold, 0.0f),
            std::fmax(c.y() - threshold, 0.0f),
            std::fmax(c.z() - threshold, 0.0f));
    }
    std::vector<float> weights = gaussian_weights(sigma);
    std::vector<vec3> blurred = blur_pass(glow, width, height, weights, true);
    blurred = blur_pass(blurred, width, height, weights, false);
    for (int i = 0; i < width * height; i++)
        image[i] += blurred[i] * strength;
}

