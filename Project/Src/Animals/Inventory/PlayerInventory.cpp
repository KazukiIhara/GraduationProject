#include "PlayerInventory.h"
#include <imgui.h>

PlayerInventory* PlayerInventory::sInstance_ = nullptr;

PlayerInventory* PlayerInventory::GetInstance() {
	if (!sInstance_){
		sInstance_ = new PlayerInventory();
	}
	return sInstance_;
}

PlayerInventory::~PlayerInventory() {
	delete sInstance_;
}

void PlayerInventory::Update() {

	if (!isHaveFood_) { return; }

	pickUpFoods_.remove_if([](const auto& food) {
		if (food.isUse) {
			return true;
		}
		return false;
	});

	isHaveFood_ = false;
}

void PlayerInventory::Debug() {
#ifdef _DEBUG

	int rabbitF = 0, deerF = 0, boarF = 0;

	if (ImGui::Begin("Inventory Food")) {

		ImGui::Text("have Food %zu", pickUpFoods_.size());

		for (auto& food : pickUpFoods_) {
			if (food.name == "RabbitMeet") {
				rabbitF++;
			}
			else if (food.name == "DeerMeet") {
				deerF++;
			}
			else if (food.name == "BoarMeet") {
				boarF++;
			}
		}

		ImGui::Text("RabbitMeet : %d", rabbitF);
		ImGui::Text("DeerMeet : %d", deerF);
		ImGui::Text("BoarMeet : %d", boarF);

	}
	ImGui::End();

#endif // _DEBUG

}

void PlayerInventory::PickUp(const std::string& dropFoodName) {
	InventoryFood inventoryFood{
		dropFoodName,false
	};
	pickUpFoods_.push_back(inventoryFood);
}

bool PlayerInventory::IsAddTheFoodInTheCharHan(const std::string& foodName) {
	for (auto& food : pickUpFoods_) {
		if (isHaveFood_) {
			break;
		}

		if (food.name == foodName) {
			food.isUse = true;
			isHaveFood_ = true;
		}
	}
	// true 炒飯に具材を入れた / false 何もない or 具材を持っていない
	return isHaveFood_;
}

const uint16_t PlayerInventory::GetFoodCount(const std::string& foodName) {
	uint16_t count = 0;
	for (auto& food : pickUpFoods_) {
		if (food.name == foodName) {
			count++;
		}
	}
	return count;
}


