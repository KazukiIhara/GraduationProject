#include "ReticleUI.h"
#include "Player/Player.h"

#include <cassert>

using namespace LGF;

void ReticleUI::Initialize() {
	// テクスチャの読み込み
	texture_ = Texture("../Assets/Textures/Reticle.png");
	// スプライトの初期化
	sprite_ = Sprite(texture_);
	// スプライトの位置を画面中央に設定
	sprite_.leftTop = {
	1280.0f * 0.5f - sprite_.size.x * 0.5f,
	720.0f * 0.5f - sprite_.size.y * 0.5f
	};
}

void ReticleUI::Update() {
	// プレイヤーのインスタンスチェック
	assert(player_ && "プレイヤーが取得されていません");

	// 調理モードに応じて表示非表示を切り替える
	player_->IsCookingMode() ? isDisplay_ = false : isDisplay_ = true;

	// 攻撃判定の有無によって色を変更
	reticleColor_ = isAttackTargetLocked_ ? Color::Red : Color::White;
}

void ReticleUI::Draw() const {
	// Reticleの描画
	if (isDisplay_) {
		sprite_.Draw(reticleColor_);
	}
}
