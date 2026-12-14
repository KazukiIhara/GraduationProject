#include "Message.h"

#include <imgui.h>
#include <cassert>

#include "LGF/LGFMath.h"
#include "AppMath/AppMath.h"

using namespace LGF;

auto easeOutBack = [](float t) {
	constexpr float c1 = 1.70158f;
	constexpr float c3 = c1 + 1.0f;

	return 1.0f + c3 * std::pow(t - 1.0f, 3.0f)
		+ c1 * std::pow(t - 1.0f, 2.0f);
	};

Message::Message() {
	//メッセージ描画オプションの初期化
	messageDrawOptions_ = {
		.color = Color::Red,
		.anchor = { 0.5f, 0.5f },
		.worldUnitsPerPixel = 0.01f,
		.mode = Font3DMode::Billboard,
		.rotation = 0.0f
	};

	//メッセージボードのトランスフォーム初期化
	messagePosition_ = kBasePosition;

}

void Message::Update(const LGF::DebugCamera3D& camera) {
	// トランスフォームの更新
	UpdateTransform(camera);

	// メッセージの進行方法が時間経過の場合、一定時間経過で会話を進める
	if (advanceType_ == AdvanceType::Time) {
		// アニメーションタイマーの更新
		advanceTimer_ += static_cast<float>(System::DeltaTime());
		if (advanceTimer_ >= kAdvanceTime_) {
			advanceTimer_ = 0.0f;
			Next();
		}
	}
}

void Message::Draw() const {
	//メッセージの描画
	if (isDisplay_) {
		message_.Draw(
			conversationData_[currentConversationIndex_],
			messagePosition_,
			messageDrawOptions_
		);
	}

	//メッセージ背景の描画
	if (isDisplay_) {
		Vector2 measure = message_.Measure(conversationData_[currentConversationIndex_]);
		Vector2 size = measure * messageDrawOptions_.worldUnitsPerPixel;
	}

}

void Message::DrawImGuiDebug() {
}

void Message::RegisterConversationData(const std::vector<std::string_view>& conversationData, AdvanceType advanceType, LGF::Vector3 position)
{
	//会話データの登録
	conversationData_ = conversationData;
	//会話の進行方法の設定
	advanceType_ = advanceType;
	//メッセージの位置の設定
	messagePosition_ = position;

	//インデックスをリセット
	currentConversationIndex_ = 0;
}

bool Message::Next()
{
	//インクリメント
	++currentConversationIndex_;

	//次がない場合
	if (currentConversationIndex_ >= conversationData_.size()) {
		// インデックスをリセット
		currentConversationIndex_ = 0;
		// メッセージを非表示にする
		isDisplay_ = false;
		// データを破棄
		conversationData_.clear();

		return false;
	}

	return true;

}

void Message::UpdateTransform(const LGF::DebugCamera3D& camera) {
	camera;
	// アニメーションタイマーの更新
	animationTimer_ += static_cast<float>(System::DeltaTime());
	if (animationTimer_ >= animationDuration_) {
		animationTimer_ = 0.0f;
		isHalfway_ = !isHalfway_;
	}


	if (!isHalfway_) {
		// 座標
		messagePosition_.y = AppMath::Lerp(kBasePosition.y - positionAmplitude_, kBasePosition.y + positionAmplitude_, easeOutBack(animationTimer_ / animationDuration_));
	}
	else {
		// 座標
		messagePosition_.y = AppMath::Lerp(kBasePosition.y + positionAmplitude_, kBasePosition.y - positionAmplitude_, easeOutBack(animationTimer_ / animationDuration_));
	}

}
