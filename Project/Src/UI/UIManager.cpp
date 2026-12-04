#include "UIManager.h"




void UIManager::Initialize() {
	reticleUI_ = std::make_unique<ReticleUI>();
	reticleUI_->Initialize();
	cookInteractUI_ = std::make_unique<CookInteractUI>();
	cookInteractUI_->Initialize();
	cookEndUI_ = std::make_unique<CookEndUI>();
	cookEndUI_->Initialize();
}

void UIManager::Update() {
	reticleUI_->Update();
	cookInteractUI_->Update();
	cookEndUI_->Update();
}

void UIManager::Draw() const {
	reticleUI_->Draw();
	cookInteractUI_->Draw();
	cookEndUI_->Draw();
}

void UIManager::SetPlayer(Player* player) {
	reticleUI_->SetPlayer(player);
	cookInteractUI_->SetPlayer(player);
	cookEndUI_->SetPlayer(player);
}
