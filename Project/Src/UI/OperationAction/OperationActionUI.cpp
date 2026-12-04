#include "OperationActionUI.h"
#include "Player/Player.h"

#include <cassert>

using namespace LGF;

void OperationActionUI::Initialize() {
	// フォント2DDrawOptionsの初期化
	font2dDrawOptions_.color = Color::White;
	font2dDrawOptions_.anchor = { 0.5f, 0.5f };
	// フォント2Dの初期化
	font2d_ = Font2D("../Assets/Fonts/OnionGeki/OnionGeki.ttf", 30u);

}

void OperationActionUI::Update() {
	// プレイヤーのインスタンスチェック
	assert(player_ && "プレイヤーが取得されていません");

	// 調理モードに応じて表示非表示を切り替える
	isDisplay_ = !player_->IsCookingMode();
}

void OperationActionUI::Draw() const {
	// UIの描画
	if (isDisplay_) {
		if (font2d_.IsValid()) {
			font2d_.Draw(text_, kBasePosition, font2dDrawOptions_);
		}
	}
}