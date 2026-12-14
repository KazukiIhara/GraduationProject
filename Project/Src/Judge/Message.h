#pragma once

#include "GameApp.h"

#include "LGF/Graphics/Font3D.h"
#include "LGF/Math/Vector3.h"

enum class AdvanceType
{
	Input,		//キー入力で進行
	Time		//時間経過で進行
};

/// <summary>
/// 3D空間のメッセージテキスト管理クラス
/// </summary>
class Message
{
private:

public:
	// =========================================================
	// Public Methods
	// =========================================================

	Message();

	void Update(const LGF::DebugCamera3D& camera);

	void Draw() const;

	void DrawImGuiDebug();

	// 会話データの登録
	void RegisterConversationData(const std::vector<std::string_view>& conversationData, AdvanceType advanceType = AdvanceType::Input, LGF::Vector3 position = kBasePosition);
	// 会話次へ
	bool Next();

	void SetIsDisplay(bool isDisplay) { isDisplay_ = isDisplay; }

private:
	// =========================================================
	// Private Methods
	// =========================================================

	void UpdateTransform(const LGF::DebugCamera3D& camera);

	// =========================================================
	// Constants
	// =========================================================

	inline static const LGF::Vector3 kBasePosition = { 8.0f, 7.0f, 9.0f };

	// =========================================================
	// Member Variables
	// =========================================================

	//ファイルのパス
	const std::string texturePath_ = "../Assets/Textures/";
	const std::string fontPath_ = "../Assets/Fonts/";

	//ひとつ分のメッセージの変数
	LGF::Font3D message_{ fontPath_ + "OnionGeki/OnionGeki.ttf", 85u };
	LGF::Font3DDrawOptions messageDrawOptions_;
	bool isDisplay_ = false;
	std::vector<std::string_view> conversationData_;
	size_t currentConversationIndex_ = 0;
	LGF::Vector3 messagePosition_;
	AdvanceType advanceType_ = AdvanceType::Input;	//会話の進行方法
	const float kAdvanceTime_ = 2.0f;	//会話の進行時間
	float advanceTimer_ = 0.0f;	//会話の進行時間計測用タイマー

	// メッセージアニメーションのための変数
	bool isHalfway_ = false;				// アニメーションの半分を超えたかどうか
	float animationTimer_ = 0.0f;			// アニメーションの経過時間
	const float animationDuration_ = 0.2f;	// アニメーションの総時間
	float positionAmplitude_ = 0.1f;		//振れ幅（座標）
	float scaleAmplitude_ = 0.08f;			//振れ幅（スケール）

};