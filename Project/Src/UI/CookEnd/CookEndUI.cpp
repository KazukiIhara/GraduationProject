#include "CookEndUI.h"
#include "CookingController/CookingSystem.h"
#include "Player/Player.h"

#include <cassert>

using namespace LGF;

void CookEndUI::Initialize() {
	// フォント2DDrawOptionsの初期化
	font2dDrawOptions_.color = Color::White;
	font2dDrawOptions_.anchor = { 0.5f, 0.5f };
	// フォント2Dの初期化
	font2d_ = Font2D("../Assets/Fonts/OnionGeki/OnionGeki.ttf", 30u);
}

void CookEndUI::Update() {
	// プレイヤーのインスタンスチェック
	assert(player_ && "プレイヤーが取得されていません");
	assert(cookingSystem_ && "調理システムが取得されていません");
	isDisplay_ = player_->IsCookingMode();
	if (cookingSystem_->IsStoveActive()) {
		text_ = "Xで消火";
	} else if (cookingSystem_->HasCompletedDish()) {
		text_ = "完成　Xで次の調理";
	} else {
		text_ = "Xで点火";
	}
}

void CookEndUI::Draw() const {
	if (isDisplay_ && font2d_.IsValid()) {
		font2d_.Draw(text_, kBasePosition, font2dDrawOptions_);
	}
}
