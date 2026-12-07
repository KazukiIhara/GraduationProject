#include "DropFoodManager.h"


DropFoodManager* DropFoodManager::sInstance_ = nullptr;

DropFoodManager* DropFoodManager::GetInstance() {
	if (sInstance_ == nullptr) {
		sInstance_ = new DropFoodManager();
	}
	
	return sInstance_;
}

DropFoodManager::~DropFoodManager() {
	delete sInstance_;
}

void DropFoodManager::Update() {
	for (auto& dropFood : dropFoods_) {
		dropFood->Update();
	}

	dropFoods_.remove_if([](std::unique_ptr<BaseDropFood>& food) {
		return food->IsPickUp();
	});
}

void DropFoodManager::Draw() {
	for (auto& dropFood : dropFoods_) {
		dropFood->Draw();
	}
}

void DropFoodManager::ActivationDropFood(const LGF::Vector3& position, const std::string& name) {
	std::unique_ptr<BaseDropFood> newDropFood = std::make_unique<BaseDropFood>();
	newDropFood->Init(position,name);
	dropFoods_.push_back(std::move(newDropFood));
}

bool DropFoodManager::DropByCollider(LGF::Collision::ColliderHandle colliderHandle) {
	if (!colliderHandle.IsValid()) {
		return false;
	}

	for (auto& dropFood : dropFoods_) {
		if (!dropFood) {
			continue;
		}
		if (dropFood->GetColliderHandle() == colliderHandle) {
			dropFood->PickUp();
			return true;
		}
	}
	return false;
}
