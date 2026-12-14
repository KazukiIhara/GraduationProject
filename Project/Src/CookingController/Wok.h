#pragma once

#include "LGF/Graphics/Model.h"
#include "LGF/Math/Vector3.h"
#include "LGF/Physics.h"

#include "../Calibration/Calibration.h"

// =========================================================
// 中華鍋クラス（左手Joy-Con操作）
// =========================================================
class Wok
{
public:
	// =========================================================
	// Public Methods
	// =========================================================

	/// <summary>
	/// コンストラクタ
	/// </summary>
	Wok(LGF::Physics::PhysicsWorld& physicsWorld, LGF::Physics::PhysicsParticleRenderGroupHandle riceRenderGroup);

	~Wok();

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update();

	/// <summary>
	/// 米を鍋に載せたまま持ち替える
	/// </summary>
	void BeginTransfer(bool snapPosition);

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw() const;

	/// <summary>
	/// ImGuiデバッグ描画
	/// </summary>
	void DrawImGuiDebug();

	// =========================================================
	// Accessor
	// =========================================================

	/// <summary>
	/// 鍋のワールド座標を取得
	/// </summary>
	const LGF::Vector3& GetPosition() const { return position_; }

	/// <summary>
	/// 鍋振りの影響を受けない基準位置を取得
	/// </summary>
	const LGF::Vector3& GetBasePosition() const { return basePosition_; }

	/// <summary>
	/// 鍋の回転を取得
	/// </summary>
	const LGF::Vector3& GetRotation() const { return rotation_; }

	/// <summary>
	/// 鍋振りアニメーションを手動で開始（デバッグ・UI用）
	/// </summary>
	void TriggerShakeAnimation()
	{
		if (transferTimeRemaining_ <= 0.0f) {
			isAnimationPlaying_ = true;
			animationTime_ = 0.0f;
		}
	}

	/// <summary>
	/// 鍋振りアニメーション中かどうか
	/// </summary>
	bool IsAnimationPlaying() const { return isAnimationPlaying_; }

	/// <summary>
	/// 鍋振りアニメーションの進行度 (0.0f ～ 1.0f)
	/// </summary>
	float GetAnimationProgress() const
	{
		return animationDuration_ > 0.0f ? std::min(animationTime_ / animationDuration_, 1.0f) : 0.0f;
	}

	/// <summary>
	/// 米の投入位置を取得
	/// </summary>
	LGF::Vector3 GetRiceSpawnPosition() const;

	/// <summary>
	/// ベース位置の設定
	/// </summary>
	/// <param name="basePos"></param>
	/// <param name="baseRot"></param>
	void SetBaseTransform(const LGF::Vector3& basePos, const LGF::Vector3& baseRot);

	/// <summary>
	/// 鍋振り許可フラグの設定
	/// </summary>
	/// <param name="canShake"></param>
	void SetCanShake(bool canShake) { canShake_ = canShake; }
		 
private:
	/// <summary>
	/// 持ち替え中の鍋と米を同じ量だけ移動させる
	/// </summary>
	void UpdateTransfer(float dt);

	/// <summary>
	/// 鍋の形状に物理オブジェクトを追従させる
	/// </summary>
	void UpdatePhysicsShape();

private:
	// =========================================================
	// Constants
	// =========================================================

	const LGF::Vector3 kBasePosition = { 0.0f, 2.5f, 0.0f };
	const LGF::Vector3 kBaseRotation = { 0.0f, 0.0f, 0.0f };

	const float kGyroTiltSensitivity = 0.25f;       // 左Joy-Conジャイロの傾き感度
	const float kGyroTiltMaxAngle = 0.45f;          // 前後左右の最大傾き角（ラジアン）
	const float kGyroTiltReturnRate = 8.0f;         // 中央へ戻る速さ（大きいほど早く戻る）
	const float kGyroTiltDeadZoneRadPerSec = 0.04f; // 角速度ノイズ除去しきい値

	// =========================================================
	// Member Variables
	// =========================================================

	LGF::Model model_{ "../Assets/Models/wok.gltf" }; // モデル
	LGF::Vector3 position_{0.0f, 0.0f, 0.0f}; // 位置
	LGF::Vector3 rotation_{0.0f, 0.0f, 0.0f}; // 回転

	LGF::Vector3 basePosition_{0.0f, 0.0f, 0.0f}; // ベース位置
	LGF::Vector3 baseRotation_{0.0f, 0.0f, 0.0f}; // ベース回転

	LGF::Physics::PhysicsWorld* physicsWorld_ = nullptr;
	LGF::Physics::KinematicObjectHandle physicsHandle_{};
	LGF::Physics::PhysicsParticleRenderGroupHandle riceRenderGroup_{};

	LGF::Vector3 transferStartPosition_{};
	LGF::Vector3 transferStartRotation_{};
	float transferDuration_ = 0.0f;
	float transferTimeRemaining_ = 0.0f;
	bool snapTransferPosition_ = false;

	std::unique_ptr<Calibration> calibration_ = nullptr; // キャリブレーション

	bool isAnimationPlaying_ = false; // アニメーション再生中かどうか
	const float animationDuration_ = 0.5f; // アニメーションの再生時間（秒）
	float animationTime_ = 0.0f; // アニメーションの経過時間（秒）

	bool canShake_ = false; // 鍋振りの許可（料理中のみ許可する）

	LGF::Vector3 gyroTiltOffset_{0.0f, 0.0f, 0.0f}; // ジャイロによる追加傾き（x:前後, z:左右）
	bool canGyroTilt_ = false;                      // プレイヤー移動中のジャイロ傾き許可フラグ
};

