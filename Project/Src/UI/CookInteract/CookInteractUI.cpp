#include "CookInteractUI.h"
#include "Player/Player.h"

#include <cassert>

using namespace LGF;

void CookInteractUI::Initialize() {
	// フォント2DDrawOptionsの初期化
	font2dDrawOptions_.color = Color::White;
	font2dDrawOptions_.anchor = { 0.5f, 0.5f };
	// フォント2Dの初期化
	font2d_ = Font2D("../Assets/Fonts/OnionGeki/OnionGeki.ttf", 85u);

}

void CookInteractUI::Update() {
	// プレイヤーのインスタンスチェック
	assert(player_ && "プレイヤーが取得されていません");

	// 調理モードに応じて表示非表示を切り替える
	isDisplay_ = player_->IsNearChineseRange() && !player_->IsCookingMode();
}

void CookInteractUI::Draw() const {
	// Reticleの描画
	if (isDisplay_) {
		if (font2d_.IsValid()) {
			font2d_.Draw(text_, kBasePosition, font2dDrawOptions_);
		}
	}
}
