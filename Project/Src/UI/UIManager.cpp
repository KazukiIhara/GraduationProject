#include "UIManager.h"

void UIManager::Initialize() {
	reticleUI_ = std::make_unique<ReticleUI>();
	reticleUI_->Initialize();
	cookInteractUI_ = std::make_unique<CookInteractUI>();
	cookInteractUI_->Initialize();
	cookEndUI_ = std::make_unique<CookEndUI>();
	cookEndUI_->Initialize();
	operationActionUI_ = std::make_unique<OperationActionUI>();
	operationActionUI_->Initialize();
	operationCookUI_ = std::make_unique<OperationCookUI>();
	operationCookUI_->Initialize();
	cookingStatusUI_ = std::make_unique<CookingStatusUI>();
	cookingStatusUI_->Initialize();
	canTalkUI_ = std::make_unique<CanTalkUI>();
	canTalkUI_->Initialize();
	inventoryUI_ = std::make_unique<InventoryUI>();
	inventoryUI_->Initialize();
}

void UIManager::Update() {
	reticleUI_->Update();
	cookInteractUI_->Update();
	cookEndUI_->Update();
	operationActionUI_->Update();
	operationCookUI_->Update();
	canTalkUI_->Update();
	inventoryUI_->Update();
}

void UIManager::UpdateCookingStatus(const LGF::Vector3& wokBasePosition, const LGF::Vector3& cameraPosition, const FriedRiceScores& scores, bool isVisible) {
	cookingStatusUI_->Update(wokBasePosition, cameraPosition, scores, isVisible);
}

void UIManager::UpdateCookingStatus(const LGF::Vector3& wokBasePosition, const LGF::Vector3& cameraPosition, const FriedRiceScores& scores, bool isVisible) {
	cookingStatusUI_->Update(wokBasePosition, cameraPosition, scores, isVisible);
}

void UIManager::Draw() const {
	reticleUI_->Draw();
	cookInteractUI_->Draw();
	cookEndUI_->Draw();
	operationActionUI_->Draw();
	operationCookUI_->Draw();
	cookingStatusUI_->Draw();
	canTalkUI_->Draw();
	inventoryUI_->Draw();
}

void UIManager::SetPlayer(Player* player) {
	reticleUI_->SetPlayer(player);
	cookInteractUI_->SetPlayer(player);
	cookEndUI_->SetPlayer(player);
	operationActionUI_->SetPlayer(player);
	operationCookUI_->SetPlayer(player);
}

void UIManager::SetCookingSystem(const CookingSystem* cookingSystem) {
	cookEndUI_->SetCookingSystem(cookingSystem);
	operationCookUI_->SetCookingSystem(cookingSystem);
}

void UIManager::SetJudgeMan(JudgeMan* judgeMan) {
	canTalkUI_->SetJudgeMan(judgeMan);
}
