#include "DropFoodManager.h"

#include "Animals/Rabbit/RabbitMeet.h"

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

	dropFoods_.remove_if([this](const std::unique_ptr<BaseDropFood>& dropFood) {
		if (dropFood && dropFood->IsPickUp()) {
			if (onFoodPickedUp_) {
				onFoodPickedUp_(dropFood->GetPosition());
			}
			return true;
		}
		return false;
	});
}

void DropFoodManager::Draw() {
	for (auto& dropFood : dropFoods_) {
		dropFood->Draw();
	}
}

void DropFoodManager::ActivationDropFood(LGF::Vector3 position) {
	std::unique_ptr<BaseDropFood> newDropFood;
	
	newDropFood = std::make_unique<RabbitMeet>();
	newDropFood->Init(position);
	dropFoods_.push_back(std::move(newDropFood));
}

void DropFoodManager::Clear() {
	dropFoods_.clear();
	onFoodPickedUp_ = nullptr;
}

