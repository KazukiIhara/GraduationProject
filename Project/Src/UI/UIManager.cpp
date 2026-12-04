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
}

void UIManager::Update() {
	reticleUI_->Update();
	cookInteractUI_->Update();
	cookEndUI_->Update();
	operationActionUI_->Update();
	operationCookUI_->Update();
}

void UIManager::Draw() const {
	reticleUI_->Draw();
	cookInteractUI_->Draw();
	cookEndUI_->Draw();
	operationActionUI_->Draw();
	operationCookUI_->Draw();
}

void UIManager::SetPlayer(Player* player) {
	reticleUI_->SetPlayer(player);
	cookInteractUI_->SetPlayer(player);
	cookEndUI_->SetPlayer(player);
	operationActionUI_->SetPlayer(player);
	operationCookUI_->SetPlayer(player);
}
