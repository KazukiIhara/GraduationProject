#include "OperationCookUI.h"
#include "CookingController/CookingSystem.h"
#include "Player/Player.h"

#include <cassert>

using namespace LGF;

void OperationCookUI::Initialize() {
	// フォント2DDrawOptionsの初期化
	font2dDrawOptions_.color = Color::White;
	font2dDrawOptions_.anchor = { 0.5f, 0.5f };
	// フォント2Dの初期化
	font2d_ = Font2D("../Assets/Fonts/OnionGeki/OnionGeki.ttf", 24u);
}

void OperationCookUI::Update() {
	// プレイヤーのインスタンスチェック
	assert(player_ && "プレイヤーが取得されていません");
	assert(cookingSystem_ && "調理システムが取得されていません");
	// 調理モードに応じて表示非表示を切り替える
	isDisplay_ = player_->IsCookingMode();
	text_ = cookingSystem_->IsStoveActive()
		? "米投入：Space / Xbox X / 右Joy-Con Y\n"
		  "鍋振り：Xbox LT / 左Joy-Con振り　　炒める：左クリック / Xbox RT / 右Joy-Con R"
		: "Enter / Xbox A / 右Joy-Con A で離れる";
}

void OperationCookUI::Draw() const {
	// UIの描画
	if (isDisplay_) {
		if (font2d_.IsValid()) {
			font2d_.Draw(text_, kBasePosition, font2dDrawOptions_);
		}
	}
}
