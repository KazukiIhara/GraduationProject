#pragma once

#include <memory>
#include "Wok.h"
#include "Ladle.h"
#include "CookingSystem.h"
#include "LGF/Math/MathConstants.h"
#include "LGF/Physics.h"

// =========================================================
// 調理器具管理クラス
// =========================================================
class CookingController
{
public:
	// =========================================================
	// Public Methods
	// =========================================================
	
	/// <summary>
	/// コンストラクタ
	/// </summary>
	CookingController(LGF::Physics::PhysicsWorld& physicsWorld, LGF::Physics::PhysicsParticleRenderGroupHandle riceRenderGroup);

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update(bool isCookingMode, bool justEnteredCookingMode, const LGF::Vector3& leftHandPos, const LGF::Vector3& rightHandPos, const LGF::Vector3& playerRot, bool useCameraFollow, const LGF::Vector3& cameraPos, float cameraYaw, float cameraPitch);

	/// <summary>
	/// 消火後に中華鍋とおたまを調理場に置く
	/// </summary>
	void ParkTools();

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
	/// 調理システムへの参照を取得
	/// </summary>
	CookingSystem& GetCookingSystem() { return *cookingSystem_; }
	const CookingSystem& GetCookingSystem() const { return *cookingSystem_; }

	/// <summary>
	/// 中華鍋への参照を取得
	/// </summary>
	Wok& GetWok() { return *wok_; }
	const Wok& GetWok() const { return *wok_; }

	/// <summary>
	/// おたまへの参照を取得
	/// </summary>
	Ladle& GetLadle() { return *ladle_; }
	const Ladle& GetLadle() const { return *ladle_; }

	// -----------------------------------------------------
	// スライド12対応：レーダーチャート & 評価データ
	// -----------------------------------------------------
	CookingParameters::RadarChartData GetRadarChartData() const { return cookingSystem_->GetRadarChartData(); }
	CookingParameters::JudgeEvaluation GetCurrentEvaluation() const { return cookingSystem_->GetCurrentEvaluation(); }

	// -----------------------------------------------------
	// VFX（エフェクト） / SE（効果音）向け出力
	// -----------------------------------------------------

	/// <summary>
	/// 湯気（白煙・Steam）の発生強度 (0.0f ～ 1.0f)
	/// </summary>
	float GetSteamIntensity() const { return cookingSystem_->GetSteamIntensity(); }

	/// <summary>
	/// 焦げ煙（黒煙・Smoke）の発生強度 (0.0f ～ 1.0f)
	/// </summary>
	float GetSmokeIntensity() const { return cookingSystem_->GetSmokeIntensity(); }

	/// <summary>
	/// 炒め音（ジュワーッ / Sizzle）の再生フラグ
	/// </summary>
	bool IsSizzling() const { return cookingSystem_->IsSizzling(); }

	/// <summary>
	/// 焦げ付き音（パチパチ警告）の再生フラグ
	/// </summary>
	bool IsBurningAlert() const { return cookingSystem_->IsBurningAlert(); }

	// -----------------------------------------------------
	// 見た目・UI・振動演出向け出力
	// -----------------------------------------------------

	/// <summary>
	/// 香りレベルを取得（1 ～ 5 の等間隔5段階）
	/// </summary>
	int GetAromaLevel() const { return cookingSystem_->GetAromaLevel(); }

	/// <summary>
	/// 焦げ具合の割合 (0.0f ～ 1.0f：焦げ色補間用)
	/// </summary>
	float GetBurntRatio() const { return cookingSystem_->GetBurntRatio(); }

	/// <summary>
	/// 炒飯の美味しそうな焼き色の割合 (0.0f ～ 1.0f：黄金色補間用)
	/// </summary>
	float GetGoldenCookRatio() const { return cookingSystem_->GetGoldenCookRatio(); }

	/// <summary>
	/// ベスト温度帯かつ適正水分量（ゴールデンゾーン）に入っているか
	/// </summary>
	bool IsInGoldenZone() const { return cookingSystem_->IsInGoldenZone(); }

	/// <summary>
	/// このフレームで鍋振りが発生したか（振動・カメラ・UIポップ用）
	/// </summary>
	bool HasJustShook() const { return cookingSystem_->HasJustShook(); }

	/// <summary>
	/// 直近の鍋振り強度
	/// </summary>
	float GetLastShakeIntensity() const { return cookingSystem_->GetLastShakeIntensity(); }

	/// <summary>
	/// 直近の鍋振りがゴールデンゾーン内で行われたか
	/// </summary>
	bool WasLastShakeInGoldenZone() const { return cookingSystem_->WasLastShakeInGoldenZone(); }

	/// <summary>
	/// このフレームで香りレベルが上がったか
	/// </summary>
	bool HasAromaLeveledUp() const { return cookingSystem_->HasAromaLeveledUp(); }

private:
	// =========================================================
	// Constants
	// =========================================================

	// カメラ基準のローカルオフセット（画面上で左右・奥行き・高さの相対位置を維持したい場合に調整）
	const LGF::Vector3 kCameraWokLocalOffset = {-1.4f, -1.0f, 3.2f};
	const LGF::Vector3 kCameraLadleLocalOffset = {0.6f, -0.6f, 3.8f};

	// 視点正面時の手持ち基本角度
	const LGF::Vector3 kWokHandBaseRot = {-0.25f, 0.0f, 0.0f};
	const LGF::Vector3 kLadleHandBaseRot = {-2.0f, 0.0f, -0.25f};
	const LGF::Vector3 kWokCookingPosition = {0.0f, 2.5f, 0.0f};
	const LGF::Vector3 kLadleCookingPosition = {0.15f, 3.0f, -0.15f};
	const LGF::Vector3 kLadleCookingRotation = {-1.35f, 0.0f, -0.25f};
	const LGF::Vector3 kLadleRestPosition = {3.46f, 2.65f, -0.07f}; // レンジ右側の調理台
	const LGF::Vector3 kLadleRestRotation = {0.0f, 0.0f, LGF::Math::HALF_PI};
	const LGF::Vector3 kCameraDishLocalOffset = {0.6f, -0.65f, 2.0f};
	const LGF::Vector3 kDishScale = {0.4f, 0.4f, 0.4f};

	// =========================================================
	// Member Variables
	// =========================================================

	// 調理器具クラス
	std::unique_ptr<Wok> wok_;
	std::unique_ptr<Ladle> ladle_;

	// 調理シミュレーションシステム
	std::unique_ptr<CookingSystem> cookingSystem_;
	LGF::Model completedDishModel_{"../Assets/Models/chahan.gltf"};
	LGF::Vector3 completedDishPosition_{};
	LGF::Vector3 completedDishRotation_{};

	bool wasCookingMode_ = false;
	bool areToolsParked_ = false;

	// 直前の鍋振り・おたま状態（トリガー検知用）
	bool prevWokShaking_ = false;
	float prevLadleOffsetZ_ = 0.0f;
};

