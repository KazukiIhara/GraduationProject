#pragma once

#include "LGF/Math/Vector4.h"
#include "LGF/Math/Matrix4x4.h"
#include "LGF/Collision/Shapes3D.h"

// =========================================================
// コライダー可視化用機能
// =========================================================
class DebugDraw {
public:
	/// <summary>
	/// AABBのワイヤーフレーム表示
	/// </summary>
	/// <param name="box"></param>
	/// <param name="color"></param>
	static void DrawAABB(const LGF::Collision::AABB& box, const LGF::Vector4& color);

	/// <summary>
	/// Sphereのワイヤーフレーム表示
	/// </summary>
	/// <param name="sphere"></param>
	/// <param name="color"></param>
	static void DrawSphere(const LGF::Vector3& center, float radius, const LGF::Vector4& color, int segments = 16);

	/// <summary>
	/// Lineの描画
	/// </summary>
	/// <param name="start"></param>
	/// <param name="end"></param>
	/// <param name="color"></param>
	static void DrawLine(const LGF::Vector3& start, const LGF::Vector3& end, const LGF::Vector4& color);
};
