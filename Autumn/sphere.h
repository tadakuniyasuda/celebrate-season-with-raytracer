// ============================================================
//  sphere.h
//  球: hittable の一種（UnityのSphereColliderのようなもの）
//  柿、栗、地面、落ち葉…などを全てこれで表現
// ============================================================
#pragma once
#include <cmath>			// std::sqrt
#include <memory> 
#include "hittable.h"

class sphere : public hittable {
public:
	// コンストラクタ: albedo と shine の代わりに material
	sphere(const vec3& center, float radius, std::shared_ptr<material> mat)
		: center(center), radius(radius), mat(mat) {
	}


	// 
	bool hit(const ray& r, float t_min, float t_max, hit_record& rec) const override
	{
		vec3 oc = r.origin() - center;
		float a = dot(r.direction(), r.direction());
		float b = 2.0f * dot(oc, r.direction());
		float c = dot(oc, oc) - radius * radius;

		float discriminant = b * b - 4.0f * a * c;
		if (discriminant < 0.0f)
		{
			return false;   // 当たらない
		}

		// まずは手前の値(小さいt)を試す
		float sqrtD = std::sqrt(discriminant);
		float t = (-b - sqrtD) / (2.0f * a);

		// 範囲外なら奥（大きいt）を試す
		if (t <= t_min || t >= t_max)
		{
			t = (-b + sqrtD) / (2.0f * a);
			if (t <= t_min || t >= t_max)
			{
				return false;	// 両方当たらない
			}
		}

		// 当たった結果をrecに記録
		rec.t = t;
		rec.p = r.at(t);
		vec3 outward_normal = (rec.p - center) / radius;
		rec.set_face_normal(r, outward_normal);
		// hit() の最後: rec.albedo / rec.shine の2行をこの1行に
		rec.mat = mat;
		return true;
	}

	// ← BVH で追加: 球を包む箱 = 中心 ± 半径（立方体）
	aabb bounding_box() const override {
		vec3 rv(radius, radius, radius);
		return aabb(center - rv, center + rv);
	}

private:
	vec3 center;
	float radius;
	std::shared_ptr<material> mat;
};