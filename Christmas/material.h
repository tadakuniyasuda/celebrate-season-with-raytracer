#pragma once
#include <cmath>
#include "hittable.h"

class material {
public: 
	virtual ~material() = default;

	// レイが当たったら次にどこに飛ぶかを決める
	// attenuation : 光の何割が残るか
	// scattered : 跳ね返った新しいレイ
	// 戻り値 false = 光が吸収されて終わり
	virtual bool scatter(const ray& r_in, const hit_record& rec, vec3& attenuation, ray& scattered) const = 0;

    virtual vec3 emitted() const { return vec3(); } // vec3() = (0,0,0) 
};

// マットな表面: ランダムな方向に跳ね返る
class lambertian : public material {
public:
    lambertian(const vec3& albedo) : albedo(albedo) {}

    bool scatter(const ray& r_in, const hit_record& rec,
        vec3& attenuation, ray& scattered) const override
    {
        vec3 direction = rec.normal + random_unit_vector();
        if (dot(direction, direction) < 1e-8f)
            direction = rec.normal;
        scattered = ray(rec.p, direction);
        attenuation = albedo;       // この面の色で光を染める
        return true;
    }

private:
    vec3 albedo;
};

// 金属: 鏡のように反射。fuzz で少しぼかす
class metal : public material {
public:
    metal(const vec3& albedo, float fuzz)
        : albedo(albedo), fuzz(fuzz < 1.0f ? fuzz : 1.0f) {
    }

    bool scatter(const ray& r_in, const hit_record& rec,
        vec3& attenuation, ray& scattered) const override
    {
        vec3 reflected = reflect(r_in.direction(), rec.normal);
        reflected = unit_vector(reflected) + fuzz * random_unit_vector();   // 少しずらす
        scattered = ray(rec.p, reflected);
        attenuation = albedo;
        // ずらした結果、表面の内側を向いてしまったら吸収されたとみなす
        return dot(scattered.direction(), rec.normal) > 0.0f;
    }

private:
    vec3 albedo;
    float fuzz;    // 0 = 完全な鏡、0.3 = 少しぼやける、1 = かなりぼやける
};

// 透明な素材（水・ガラス）: 屈折するか、反射する
class dielectric : public material {
public:
    dielectric(float refraction_index) : refraction_index(refraction_index) {}

    bool scatter(const ray& r_in, const hit_record& rec,
        vec3& attenuation, ray& scattered) const override
    {
        attenuation = vec3(1.0f, 1.0f, 1.0f);   // 透明: 光を吸収しない

        // 外から入るときは 1/n、中から出るときは n
        float ri = rec.front_face ? (1.0f / refraction_index) : refraction_index;

        vec3 unit_direction = unit_vector(r_in.direction());
        float cos_theta = std::fmin(dot(-unit_direction, rec.normal), 1.0f);
        float sin_theta = std::sqrt(1.0f - cos_theta * cos_theta);

        // 全反射: 屈折できない角度
        bool cannot_refract = ri * sin_theta > 1.0f;

        vec3 direction;
        if (cannot_refract || reflectance(cos_theta, ri) > random_float())
            direction = reflect(unit_direction, rec.normal);    // 反射
        else
            direction = refract(unit_direction, rec.normal, ri); // 屈折

        scattered = ray(rec.p, direction);
        return true;
    }

private:
    float refraction_index;   // 空気 1.0 / 水 1.33 / ガラス 1.5

    // Schlick の近似: 角度によって反射する割合が変わる（フレネル効果）
    static float reflectance(float cosine, float ri) {
        float r0 = (1.0f - ri) / (1.0f + ri);
        r0 = r0 * r0;
        return r0 + (1.0f - r0) * std::pow(1.0f - cosine, 5.0f);
    }
};

class diffuse_light : public material {
public:
    diffuse_light(const vec3& color) : color(color) {}

    bool scatter(const ray&, const hit_record&, vec3&, ray&) const override {
        // todo : ひかりは跳ね返らない
        return false;
    }
    // emitted() を上書きして自分の色を返す
    vec3 emitted() const override { return color; }

private:
    vec3 color;

};