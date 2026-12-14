#pragma once

#include <unordered_map>

#include "GameApp.h"
#include "LGF/Graphics/Skybox.h"
#include "LGF/Graphics/ToonLighting.h"
#include "LGF/Physics.h"
#include "LGF/VFX/EffectWorld.h"

// Application
#include "Player/Player.h"
#include "CookingController/CookingController.h"
#include "Cooking/IngredientManager.h"
#include "Stage/StageManager.h"
#include "judge/JudgeManager.h"
#include "Animals/SetUp/SpawnAnimals.h"
#include "Animals/SetUp/DropFoodManager.h"
#include "UI/UIManager.h"

// =========================================================
// ゲームプレイシーンクラス
// =========================================================
class GamePlayScene : public GameApp::Scene
{
public:
	explicit GamePlayScene(const InitData& init);
	~GamePlayScene() override;

	void Update() override;

	void Draw() const override;

	/// <summary>
	/// 入力によるカメラ更新処理
	/// </summary>
	void UpdateCamera();

	/// <summary>
	/// カーソルの表示状態を反映
	/// </summary>
	/// <param name="visible"></param>
	void ApplyCursorVisibility(bool visible);

#ifdef _DEBUG
	/// <summary>
	/// 画面効果のデバッグUIを描画
	/// </summary>
	void DrawScreenEffectDebugWindow();

	/// <summary>
	/// デバッグUIの設定をポストプロセスへ反映
	/// </summary>
	void ApplyScreenEffectSettings();
#endif

private:
	void UpdateStoveInput();
	bool IsStoveToggleTriggered() const;

	// =========================================================
	// Constants
	// =========================================================

	const LGF::Vector3 kFixedCameraPosition_{0.0f, 10.0f, -25.0f}; // 固定カメラの位置
	const LGF::Vector3 kFixedCameraRotation_{0.9f, 0.0f, 0.0f}; // 固定カメラの回転

	const float kDeadZone = 0.15f; // スティックのデッドゾーン
	const float kStickSensitivity = 2.5f; // スティック感度
	const float kMouseSensitivity = 0.25f; // マウス感度
	const float kPitchLimit = 1.55f; // Pitchの回転制限

	const float kRayMaxDistance = 15.0f; // プレイヤーの攻撃時リーチ

	const float kSkyBoxRotationSpeed_ = 0.025f; // Skyboxの回転速度

	const float kGyroSensitivity = 1.0f; // ジャイロ感度（視点操作）
	const float kGyroDeadZoneRadPerSec = 0.06f; // 角速度のドリフト除去しきい値
	const float kGyroSmoothFactor = 0.35f; // 平滑化係数

	const float kPitchCenterResetSpeed = 14.0f; // 上下中央戻しの補間速度

	// =========================================================
	// Member Variables
	// =========================================================

#ifdef _DEBUG
	struct ScreenEffectSettings {
		struct BloomSettings {
			bool enabled = false;
			float threshold = 1.0f;
			float softKnee = 0.5f;
			float intensity = 0.15f;
			float radius = 0.7f;
		};

		struct ColorAdjustmentSettings {
			bool enabled = false;
			float brightness = 0.0f;
			float contrast = 1.0f;
			float saturation = 1.0f;
			float intensity = 1.0f;
			LGF::Vector4 tint = LGF::Color::White;
		};

		struct LensDistortionSettings {
			bool enabled = false;
			float distortion = 0.15f;
			float scale = 1.0f;
			LGF::Vector2 center = {0.5f, 0.5f};
		};

		struct RadialBlurSettings {
			bool enabled = false;
			LGF::Vector2 center = {0.5f, 0.5f};
			float strength = 0.08f;
			float sampleCount = 12.0f;
		};

		struct VignetteSettings {
			bool enabled = false;
			float intensity = 0.25f;
			float smoothness = 0.5f;
			float roundness = 1.0f;
			LGF::Vector4 color = LGF::Color::Black;
		};

		struct SharpenSettings {
			bool enabled = false;
			float intensity = 0.5f;
			float threshold = 0.02f;
		};

		struct FxaaSettings {
			bool enabled = false;
			float edgeThreshold = 0.125f;
			float minimumEdgeThreshold = 0.0312f;
			float blendStrength = 0.75f;
		};

		struct OrderedDitheringSettings {
			bool enabled = false;
			float colorSteps = 8.0f;
			float intensity = 1.0f;
			float scale = 1.0f;
		};

		float exposureEV = 0.0f;
		BloomSettings bloom{};
		ColorAdjustmentSettings colorAdjustment{};
		bool grayscaleEnabled = false;
		float grayscaleIntensity = 1.0f;
		bool posterizationEnabled = false;
		float posterizationColorSteps = 8.0f;
		float posterizationIntensity = 1.0f;
		bool sepiaEnabled = false;
		float sepiaIntensity = 1.0f;
		bool colorInversionEnabled = false;
		float colorInversionIntensity = 1.0f;
		LensDistortionSettings lensDistortion{};
		RadialBlurSettings radialBlur{};
		bool chromaticAberrationEnabled = false;
		float chromaticAberrationIntensity = 2.0f;
		VignetteSettings vignette{};
		SharpenSettings sharpen{};
		FxaaSettings fxaa{};
		bool pixelationEnabled = false;
		float pixelSize = 8.0f;
		OrderedDitheringSettings orderedDithering{};
	};

	LGF::PostProcessProfileHandle postProcessProfile_{};
	ScreenEffectSettings screenEffectSettings_{};
#endif

	mutable LGF::DebugCamera3D camera_;
	LGF::DirectionalLight light_;
	LGF::ToonLighting toonLighting_;
	LGF::Grid3D grid_{ 20.0f, 1.0f };
	LGF::Physics::PhysicsWorld physicsWorld1_; // 炒飯と判定を取るものだけ
	LGF::Physics::PhysicsWorld physicsWorld2_; // それ以外（ステージ上のオブジェクトなど）
	LGF::Physics::StaticObjectHandle floorPhysicsHandle_{};
	LGF::InputCommand openFeatureShowcaseCommand_{ "Showcase.Open" };

	// スカイボックス
	LGF::Skybox skybox_{"../Assets/Textures/skybox.png"};

	// プレイヤー
	std::unique_ptr<Player> player_;
	// 調理器具マネージャー
	std::unique_ptr<CookingController> cookingController_;
	// 食材マネージャー
	std::unique_ptr<IngredientManager> ingredientManager_;
	// ステージオブジェクト管理クラス
	std::unique_ptr<StageManager> stageManager_;
	// 審査員マネージャー
	std::unique_ptr<JudgeManager> judgeManager_;

	// 敵召喚処理(マネージャー)
	std::unique_ptr<SpawnAnimals> spawnAnimals_;

	// UIマネージャー
	std::unique_ptr<UIManager> uiManager_;

	// マウス入力による視点操作の有効状態
	bool isMouseCameraEnabled_ = true;
	// カメラのプレイヤー追従の有効状態
	bool isCameraFollowEnabled_ = true;
	// カーソルの表示状態
	bool isCursorVisible_ = false;

	// プレイヤーの攻撃判定用
	bool isAttackRayActiveThisFrame_ = false; // 攻撃判定発生時フラグ
	mutable LGF::Vector3 attackRayStart_ = {0.0f, 0.0f, 0.0f};
	mutable LGF::Vector3 attackRayEnd_ = {0.0f, 0.0f, 0.0f};
	mutable LGF::Vector4 attackRayColor_ = {1.0f, 0.2f, 0.2f, 1.0f};

	// ジャイロ視点操作関連
	bool isGyroCameraEnabled_ = true; // ジャイロ視点操作の有効状態
	LGF::Vector2 gyroSmoothedDelta_{0.0f, 0.0f}; // 平滑化後の変化値
	LGF::Vector3 gyroBias_{0.0f, 0.0f, 0.0f}; // 静止時バイアス補正用
	int gyroCalibrationSamples_ = 0; // キャリブレーションサンプル数
	int gyroInitSamples_ = 0;
	LGF::Vector2 gyroSmoothedStep_{0.0f, 0.0f};
	bool isResettingPitchToCenter_ = false; // Yボタンによる上下中央戻し中フラグ

	// 戦闘エフェクト（攻撃ヒット・敵消滅）
	LGF::VFX::EffectWorld combatEffectWorld_;
	LGF::VFX::Effect attackHitEffect_;
	LGF::VFX::Effect enemyDisappearEffect_;
	LGF::VFX::Effect runDustEffect_;
	LGF::VFX::Effect rabbitHopDustEffect_;
	LGF::VFX::Effect enemyAlertEffect_;
	LGF::VFX::Effect dropFoodGlowEffect_;
	LGF::VFX::Effect itemPickupEffect_;
	float attackHitEffectScale_ = 1.0f;
	float enemyDisappearEffectScale_ = 1.0f;
	float runDustEffectScale_ = 1.0f;
	float rabbitHopDustEffectScale_ = 1.0f;
	float enemyAlertEffectScale_ = 1.0f;
	float boarDustBackOffset_ = 2.0f;
	float deerDustBackOffset_ = 2.2f;
	float dropFoodGlowEffectScale_ = 1.0f;
	float itemPickupEffectScale_ = 1.0f;
	float dropFoodPickupRadius_ = 2.5f;

	struct MovingDustTracker {
		LGF::Vector3 prevPosition{ 0.0f, 0.0f, 0.0f };
		LGF::VFX::EffectHandle handle{};
		LGF::VFX::EffectHandle alertHandle{};
		bool initialized = false;
		bool wasAirborne = false;
		bool wasAnticipating = false;
	};

	LGF::VFX::EffectHandle playerRunDustHandle_{};
	LGF::Vector3 prevPlayerPosition_{ 0.0f, 0.0f, 0.0f };
	bool hasPrevPlayerPosition_ = false;
	std::unordered_map<const BaseAnimal*, MovingDustTracker> animalDustTrackers_;
	std::unordered_map<const BaseDropFood*, LGF::VFX::EffectHandle> dropFoodGlowHandles_;
};

