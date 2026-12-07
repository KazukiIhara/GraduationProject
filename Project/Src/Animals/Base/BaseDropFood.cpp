#include "BaseDropFood.h"
#include "LGF/Parameter.h"
#include "Collision/CollisionManager.h"
#include "DebugDraw/DebugDraw.h"
#include "Animals/Inventory/PlayerInventory.h"

using namespace LGF;

void BaseDropFood::Init(const LGF::Vector3& bornPosition, const std::string& name) {
	position_ = bornPosition;

	dropName_ = name + "Meet";

	ParameterDocument document;
	const ParameterIoResult result = document.Load("../Assets/Parameters/" + dropName_ + ".json");

	if (!result) {
		throw std::runtime_error(result.message);
	}

	object_ = LGF::Model("../Assets/Models/dropFood/" + dropName_ + ".gltf");

	LGF::Collision::ColliderOptions option;
	option.tag = dropName_;

	LGF::Collision::AABB aabb = {
		position_ - kScale_,
		position_ + kScale_
	};

	colliderHandle_ = CollisionManager::GetInstance()->AddCollider(aabb, option);
}

void BaseDropFood::Update() {
	rotate_.y += kAnimationRotatePower_ * (float)System::DeltaTime();

	animationTranslateUpDown_ += (float)System::DeltaTime();
	float upDown = sin(animationTranslateUpDown_) / 2.0f;
	position_.y = upDown + kFixPositionY_;

	LGF::Collision::AABB aabb = {
		position_ - kScale_,
		position_ + kScale_
	};

	CollisionManager::GetInstance()->SetShape(colliderHandle_, aabb);
}

void BaseDropFood::Draw() {
	Matrix4x4 worldMatrix = Math::MakeAffineMatrix(kScale_, Math::MakeQuaternion(rotate_), position_);
	object_.Draw(worldMatrix);


#ifdef _DEBUG
	// コライダーデバッグ描画
	auto stateOpt = CollisionManager::GetInstance()->GetColliderState(colliderHandle_);
	if (stateOpt.has_value()) {
		if (std::holds_alternative<LGF::Collision::AABB>(stateOpt->shape)) {
			DebugDraw::DrawAABB(std::get<LGF::Collision::AABB>(stateOpt->shape), { 0.0f, 1.0f, 0.0f, 1.0f });
		}
	}
#endif

}


void BaseDropFood::PickUp() {
	PlayerInventory::GetInstance()->PickUp(dropName_);
	isPickUp_ = true;
}
