#include "BaseDropFood.h"
#include "LGF/Parameter.h"

using namespace LGF;

void BaseDropFood::Init(const LGF::Vector3& bornPosition, const std::string& name) {
	position_ = bornPosition;

	const std::string dropName = name + "Meet";

	ParameterDocument document;
	const ParameterIoResult result = document.Load("../Assets/Parameters/" + dropName + ".json");

	if (!result) {
		throw std::runtime_error(result.message);
	}

	object_ = LGF::Model("../Assets/Models/dropFood/" + dropName + ".gltf");
}

void BaseDropFood::Update() {
	rotate_.y += kAnimationRotatePower_ * (float)System::DeltaTime();

	animationTranslateUpDown_ += (float)System::DeltaTime();
	float upDown = sin(animationTranslateUpDown_) / 2.0f;
	position_.y = upDown + kFixPositionY_;
}

void BaseDropFood::Draw() {
	Matrix4x4 worldMatrix = Math::MakeAffineMatrix(kScale_, Math::MakeQuaternion(rotate_), position_);
	object_.Draw(worldMatrix);
}

void BaseDropFood::PickUp() {
	isPickUp_ = true;
}

