#pragma once

#include "LGF/Graphics/Model.h"
#include "LGF/Math/Vector3.h"
#include "Message.h"
#include "CookingController/CookingParameters.h"

class Player;

/// <summary>
/// 審査員の状態
/// JP=JudgeProgress(審査進行具合)の略
/// </summary>
enum class JudgeManState
{
	Idle,				// 待機状態
	Talking,			// 会話中（デフォルト会話）
	JP_Introduction,	// 導入
	JP_Tasting,			// 試食
	JP_Impression,		// 感想
	JP_UIDisplay,		// UI表示
	JP_Conclusion,		// 締め
};

// =========================================================
// 審査員クラス
// モデルの描画、会話の管理などを行う
// =========================================================
class JudgeMan
{
public:
	// =========================================================
	// Public Methods
	// =========================================================

	/// <summary>
	/// コンストラクタ
	/// </summary>
	JudgeMan();

	/// <summary>
	/// 更新処理。完成した皿を受け取ったフレームは true を返す
	/// </summary>
	bool Update(const Player* player, const LGF::DebugCamera3D& camera);

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw() const;

	/// <summary>
	/// ImGuiデバッグ描画
	/// </summary>
	void DrawImGuiDebug();

	bool GetIsNearJudgeMan() const { return isNearJudgeMan_; }

	void SetEvaluationGrade(CookingParameters::JudgeGrade grade) { grade_ = grade; }

private:
	// =========================================================
	// Internal Methods
	// =========================================================

private:
	// =========================================================
	// Instance
	// =========================================================

	std::unique_ptr<Message> message_;

	// =========================================================
	// Constants
	// =========================================================

	const LGF::Vector3 kBasePosition = { 0.0f, 0.0f, 9.0f };
	const LGF::Vector3 kBaseRotation = { 0.0f, 0.0f, 0.0f, };


	// =========================================================
	// Member Variables
	// =========================================================

	//通常時のモデル
	LGF::ModelAnimationPlayOptions opt;
	LGF::Model model_{ "../Assets/Models/judgeman/normal/judgeman.gltf" }; // モデル
	LGF::ModelAnimator modelAnimator_{ model_ };

	//試食時のモデル
	LGF::ModelAnimationPlayOptions optTasting;
	LGF::Model modelTasting_{ "../Assets/Models/judgeman/eating/judgeman_Eating.gltf" }; // モデル
	LGF::ModelAnimator modelAnimatorTasting_{ modelTasting_ };

	LGF::Vector3 position_{}; // 現在の位置
	LGF::Vector3 rotation_{}; // 現在の回転

	//会話変数
	JudgeManState state_ = JudgeManState::Idle; // 審査員の状態
	const float talkDistance_ = 10.0f; // プレイヤーとの会話距離

	bool isNearJudgeMan_ = false; // 審査員の範囲内にいるか
	bool wasCookingMode_ = false; // 前フレームの調理モード

	const float tastingTime_ = 2.0f; // 試食時間
	float tastingTimer_ = 0.0f; // 試食タイマー

	//評価変数
	CookingParameters::JudgeGrade grade_ = CookingParameters::JudgeGrade::None; // 評価ランク

};

