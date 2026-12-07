#include "AppMath.h"

float AppMath::Lerp(float start, float end, float t)
{
	return start + (end - start) * t;
}

LGF::Vector3 AppMath::Lerp(LGF::Vector3 start, LGF::Vector3 end, float t) {
	LGF::Vector3 answer;
	answer.x = start.x + (end.x - start.x) * t;
	answer.y = start.y + (end.y - start.y) * t;
	answer.z = start.z + (end.z - start.z) * t;
	return answer;
}

LGF::Vector3 AppMath::CalculateCameraPosition(const LGF::Vector3& target, float pitch, float distance) {
	const LGF::Matrix4x4 rotation = LGF::Math::MakeRotateXMatrix(pitch);
	const LGF::Vector3 offset = LGF::Math::TransformNormal({0.0f, 0.0f, -distance}, rotation);
	return target + offset;
}
