#include "CookingSystem.h"
#include "Wok.h"

#include <imgui.h>
#include <cmath>
#include <algorithm>
#include <filesystem>
#include "LGF/System.h"

namespace {
	constexpr float kIngredientCoolingFactor = 0.4f;      // 具材投入時の温度低下係数
	constexpr float kBurntDegradationThreshold = 30.0f;    // 焦げによる劣化開始閾値 (%)a
	constexpr float kBurntAromaPenaltyRate = 1.0f;        // 焦げによる香り低下速度
	constexpr float kBurntFluffinessPenaltyRate = 0.8f;   // 焦げによるパラパラ度低下速度

	std::filesystem::path ResolveSoundPath(const char* fileName)
	{
		std::filesystem::path p1 = std::filesystem::absolute(std::filesystem::path("../Assets/Sounds") / fileName);
		if (std::filesystem::exists(p1)) {
			return p1;
		}
		std::filesystem::path p2 = std::filesystem::absolute(std::filesystem::path("Assets/Sounds") / fileName);
		if (std::filesystem::exists(p2)) {
			return p2;
		}
		return p1;
	}

	std::filesystem::path ResolveEffectPath(const char* fileName)
	{
		std::filesystem::path p1 = std::filesystem::path("../Assets/Effects/Effekseer") / fileName;
		if (std::filesystem::exists(p1)) {
			return p1;
		}
		std::filesystem::path p2 = std::filesystem::path("Assets/Effects/Effekseer") / fileName;
		if (std::filesystem::exists(p2)) {
			return p2;
		}
		return p1;
	}
}

CookingSystem::CookingSystem()
{
	// 外部パラメータファイルをロード。存在しなければデフォルト設定で自動生成
	if (!config_.LoadFromFile()) {
		config_.SaveToFile();
	}
	InitializeAudio();
	InitializeVFX();
	Reset();
}

CookingSystem::~CookingSystem()
{
	StopAllAudio();
	StopAllVFX();
}

void CookingSystem::Reset()
{
	cookingSe_.Stop();
	shakeSe_.Stop();
	if (effectWorld_.IsPlaying(steamHandle_)) {
		effectWorld_.Stop(steamHandle_);
	}
	if (effectWorld_.IsPlaying(smokeHandle_)) {
		effectWorld_.Stop(smokeHandle_);
	}

	parameters_ = CookingParameters{};
	completedDishEvaluation_ = {};
	hasCompletedDish_ = false;
	parameters_.fluffiness = 0.0f;
	parameters_.aroma = 0.0f;
	parameters_.volume = 0.0f; // volume は米の量から算出（初期値は0）
	parameters_.temperature = config_.initTemperature;
	parameters_.umami = 0.0f;
	parameters_.moisture = 0.0f;
	parameters_.burnt = 0.0f;
	parameters_.shakeCount = 0;
	parameters_.verticalShakeCount = 0;
	parameters_.horizontalShakeCount = 0;
	parameters_.stirCount = 0;
	parameters_.riceAmount = 0.0f;
	parameters_.addedIngredients.clear();
	parameters_.addedIngredientNames.clear();

	// 初期ご飯を投入（バインド先がない場合のみ単体テスト用初期値投入）
	if (!boundFriedRice_) {
		AddRice(150.0f);
	} else {
		boundFriedRice_->Reset();
	}

	isCookingMode_ = true;
	isWokShaking_ = false;
	ladleStirStrength_ = 0.0f;

	heatSource_.Extinguish();
	heatExposureTimer_ = 0.0f;
	isHeating_ = false;

	isDebugPause_ = false;
	isDebugForceCookingStation_ = false;

	pendingJustShook_ = false;
	justShookThisFrame_ = false;
	lastShakeIntensity_ = 0.0f;
	lastShakeInGoldenZone_ = false;
	prevAromaLevel_ = GetAromaLevel();
	aromaLeveledUpThisFrame_ = false;
}

void CookingSystem::StartCooking() {
	if (!boundFriedRice_ || IsStoveActive()) {
		return;
	}

	Reset();
	boundFriedRice_->SetState(FriedRiceState::Cooking);
	heatSource_.Ignite();
	isHeating_ = true;
}

void CookingSystem::FinishCooking() {
	if (!boundFriedRice_ || !IsStoveActive()) {
		return;
	}

	heatSource_.Extinguish();
	isHeating_ = false;
	if (boundFriedRice_->GetRiceAmount() <= 0.0f) {
		boundFriedRice_->SetState(FriedRiceState::NotStarted);
		return;
	}

	// 投入直後に消火しても最後に入れた米と具材を評価に反映する
	SyncWithFriedRice(*boundFriedRice_);
	completedDishEvaluation_ = GetCurrentEvaluation();
	hasCompletedDish_ = true;
	boundFriedRice_->SetState(FriedRiceState::Completed);
}

void CookingSystem::Update(
	float deltaTime,
	bool isCookingMode,
	bool isWokShaking,
	float ladleStirStrength)
{
	if (deltaTime <= 0.0f) {
		return;
	}

	// 今フレームの瞬間イベントフラグを確定・初期化
	justShookThisFrame_ = pendingJustShook_;
	pendingJustShook_ = false;
	aromaLeveledUpThisFrame_ = false;

	// デバッグ用強制フラグが有効な場合は強制的に調理場（コンロ前）にいる扱いにする
	isCookingMode_ = isDebugForceCookingStation_ ? true : isCookingMode;
	isWokShaking_ = isWokShaking;
	ladleStirStrength_ = ladleStirStrength;

	// デバッグ用一時停止が有効な場合はシミュレーションの進行を止める
	if (isDebugPause_) {
		UpdateAudio();
		return;
	}

	// 外部CookingFriedRiceとバインドされている場合、米・食材の増加を同期
	if (boundFriedRice_) {
		SyncWithFriedRice(*boundFriedRice_);
	}

	// volume は CookingFriedRice（または parameters_.riceAmount）の米の量のみを参照
	// 目標米量（config_.targetRiceAmount: デフォルト150g = 一人前）で 100% となるように算出
	float riceAmount = boundFriedRice_ ? boundFriedRice_->GetRiceAmount() : parameters_.riceAmount;
	float targetRice = (config_.targetRiceAmount > 0.0f) ? config_.targetRiceAmount : 150.0f;
	parameters_.volume = (riceAmount / targetRice) * 100.0f;

	// 1. 火元による熱伝達と冷却（温度は米がなくても常に変化）
	UpdateHeat(deltaTime);

	// 米が入っている場合のみ、温度以外のパラメータ変化（水分蒸発・焦げ・香り拡散・炒め）を更新
	if (parameters_.riceAmount > 0.0f) {
		// 2. 水分蒸発と焦げの進行
		UpdateMoistureAndBurnt(deltaTime, isWokShaking);

		// 3. 香りの自然拡散
		UpdateAroma(deltaTime);

		// 4. おたまによる継続的な炒め処理
		if (ladleStirStrength > 0.05f) {
			float stirAmount = ladleStirStrength * deltaTime;
			// 炒めることで具材が均一になり旨味UP
			parameters_.umami += config_.ladleUmamiRate * stirAmount;
			// 水分が適正ならパラパラ度も微増
			if (parameters_.moisture < 50.0f && parameters_.temperature >= 100.0f) {
				parameters_.fluffiness += config_.ladleFluffinessRate * stirAmount;
			}
		}
	}

	// パラメータを規定範囲内にクランプ
	parameters_.ClampAll();

	// 香りレベルアップの瞬間検知
	int currentAromaLevel = GetAromaLevel();
	aromaLeveledUpThisFrame_ = (currentAromaLevel > prevAromaLevel_);
	prevAromaLevel_ = currentAromaLevel;

	// 5. 調理状態（FriedRiceState）の更新と同期
	if (boundFriedRice_ && boundFriedRice_->GetState() != FriedRiceState::Completed) {
		if (parameters_.burnt >= config_.judge.burntFailThreshold) {
			boundFriedRice_->SetState(FriedRiceState::Burned);
		} else if (boundFriedRice_->GetState() == FriedRiceState::NotStarted && parameters_.riceAmount > 0.0f) {
			boundFriedRice_->SetState(FriedRiceState::Cooking);
		}
	}

	// 6. 効果音（SE）の再生・音量更新
	UpdateAudio();

	// 7. エフェクト（VFX / Effekseer）の更新
	UpdateVFX(deltaTime);
}

void CookingSystem::ProcessLadleSwing(float swingDeltaZ, float deltaTime)
{
	if (deltaTime <= 0.0f) return;

	// スイングの速さ (速度) を算出
	float speed = std::abs(swingDeltaZ) / deltaTime;
	// 速度に応じた強度 (0.0f ～ 1.0f)
	float strength = std::clamp(speed / config_.ladleSwingSpeedScale, 0.0f, 1.0f);

	ladleStirStrength_ = strength;
	if (strength > config_.ladleSwingThreshold) {
		OnLadleStir(strength);
	}
}

int CookingSystem::GetAromaLevel() const
{
	float aroma = parameters_.aroma;
	if (aroma < config_.aromaLevelThreshold1) return 1;
	if (aroma < config_.aromaLevelThreshold2) return 2;
	if (aroma < config_.aromaLevelThreshold3) return 3;
	if (aroma < config_.aromaLevelThreshold4) return 4;
	return 5;
}

void CookingSystem::OnWokShake(float shakeIntensity)
{
	// デフォルトは縦あおり振りとして処理
	OnWokShake(WokShakeDirection::Vertical, shakeIntensity);
}

void CookingSystem::OnWokShake(WokShakeDirection direction, ShakeStrengthLevel strengthLevel)
{
	float intensity = 0.0f;
	switch (strengthLevel)
	{
	case ShakeStrengthLevel::Weak:
		intensity = config_.strengthWeakCoeff;
		break;
	case ShakeStrengthLevel::Medium:
		intensity = config_.strengthMediumCoeff;
		break;
	case ShakeStrengthLevel::Strong:
		intensity = config_.strengthStrongCoeff;
		break;
	default:
		return;
	}

	OnWokShake(direction, intensity);
}

void CookingSystem::OnWokShake(WokShakeDirection direction, float intensity)
{
	if (intensity <= 0.0f) return;

	bool inGolden = IsInGoldenZone();

	// 鍋振り回数をカウント
	parameters_.shakeCount++;

	// 水分と温度による「黄金炒飯ゾーン」の効率倍率
	float efficiency = 1.0f;
	if (parameters_.temperature >= config_.goldenZoneTempMin) {
		if (parameters_.moisture >= config_.goldenZoneMoistMin && parameters_.moisture <= config_.goldenZoneMoistMax) {
			efficiency = config_.goldenZoneEfficiency;
		} else if (parameters_.moisture > config_.goldenZoneMoistMax) {
			efficiency = config_.wetZoneEfficiency;
		} else {
			efficiency = config_.dryZoneEfficiency;
		}
	}

	// 向きに応じた効果の適用
	switch (direction)
	{
	case WokShakeDirection::Vertical:
		// 縦振り（あおり・浮かし）：宙に舞うことでパラパラ度・香り・水分蒸発・冷却
		parameters_.verticalShakeCount++;
		// 米が入っている場合のみ温度以外のパラメータを変化
		if (parameters_.riceAmount > 0.0f) {
			parameters_.fluffiness += config_.shakeFluffinessVertical * intensity * efficiency;
			parameters_.aroma += config_.shakeAromaVertical * intensity;
			parameters_.moisture = std::max(0.0f, parameters_.moisture - config_.shakeMoistureLossVertical * intensity);
		}
		parameters_.temperature = std::max(config_.roomTemperature, parameters_.temperature - config_.shakeCoolingVertical * intensity);
		break;

	case WokShakeDirection::Horizontal:
		// 横振り（水平回し・鍋肌）：均一加熱で旨味UP、鍋肌で焦げ防止、マイルドな冷却
		parameters_.horizontalShakeCount++;
		// 米が入っている場合のみ温度以外のパラメータを変化
		if (parameters_.riceAmount > 0.0f) {
			parameters_.umami += config_.shakeUmamiHorizontal * intensity;
			parameters_.fluffiness += config_.shakeFluffinessHorizontal * intensity * efficiency;
		}
		parameters_.temperature = std::max(config_.roomTemperature, parameters_.temperature - config_.shakeCoolingHorizontal * intensity);
		break;

	default:
		break;
	}

	// 鍋を振ることで火元からの放置タイマーがリセットされる（焦げ付き防止）
	heatExposureTimer_ = 0.0f;

	// パラメータをクランプ
	parameters_.ClampAll();

	// 瞬間イベント（振動・UI・カメラ等向け）を記録
	pendingJustShook_ = true;
	lastShakeIntensity_ = intensity;
	lastShakeInGoldenZone_ = inGolden;

	// 鍋振りSEの再生
	PlayShakeSE(intensity);

	// 鍋振りVFXの再生
	PlayShakeVFX(intensity);
}

void CookingSystem::OnLadleStir(float stirIntensity)
{
	if (stirIntensity <= 0.0f) return;

	parameters_.stirCount++;

	// 米が入っている場合のみ温度以外のパラメータを変化
	if (parameters_.riceAmount > 0.0f) {
		// 単発炒めアクションによる効果
		parameters_.umami += config_.ladleStirUmamiInstant * stirIntensity;

		// 水分量が適正で加熱中ならパラパラ度も微増
		if (parameters_.moisture < 50.0f && parameters_.temperature >= 100.0f) {
			parameters_.fluffiness += config_.ladleStirFluffinessInstant * stirIntensity;
		}
	}

	// 具材をかき混ぜることで焦げタイマーを少し緩和
	heatExposureTimer_ = std::max(0.0f, heatExposureTimer_ - 0.5f * stirIntensity);

	parameters_.ClampAll();
}

void CookingSystem::AddRice(float amount)
{
	if (amount <= 0.0f) return;

	// バインド先のCookingFriedRiceがある場合、そちらにも米の量を反映
	if (boundFriedRice_) {
		float expectedTotal = parameters_.riceAmount + amount;
		if (boundFriedRice_->GetRiceAmount() < expectedTotal) {
			boundFriedRice_->AddRice(expectedTotal - boundFriedRice_->GetRiceAmount());
		}
	}

	bool wasEmpty = (parameters_.riceAmount <= 0.0f);

	parameters_.riceAmount += amount;
	// volume は米の総量から直接算出（目標米量 config_.targetRiceAmount で100%）
	float targetRice = (config_.targetRiceAmount > 0.0f) ? config_.targetRiceAmount : 150.0f;
	parameters_.volume = (parameters_.riceAmount / targetRice) * 100.0f;

	if (wasEmpty) {
		// 初回米投入時に初期パラメータを設定
		parameters_.fluffiness = config_.initFluffiness;
		parameters_.aroma = config_.initAroma;
		parameters_.umami = config_.initUmami;
		parameters_.moisture = config_.initMoisture;
	} else {
		// 2回目以降の米追加時はボーナス差分（味が薄まる、水分増加など）を反映
		float scale = amount / 100.0f; // 基準100gに対するスケール
		auto bonus = config_.GetIngredientBonus("Rice");

		parameters_.umami += bonus.umami * scale;
		parameters_.aroma += bonus.aroma * scale;
		parameters_.moisture += bonus.moisture * scale;
	}

	// 冷たい米の投入による温度低下
	float scale = amount / 100.0f;
	auto bonus = config_.GetIngredientBonus("Rice");
	float cooling = (bonus.volume * scale) * kIngredientCoolingFactor;
	parameters_.temperature = std::max(config_.roomTemperature, parameters_.temperature - cooling);

	parameters_.addedIngredientNames.push_back("Rice");
	parameters_.ClampAll();

	PlayIngredientSplashVFX(amount / 100.0f);
}

void CookingSystem::AddIngredient(IngredientType type, float amount)
{
	if (amount <= 0.0f) return;

	// バインド先のCookingFriedRiceがある場合、そちらにも食材を反映
	if (boundFriedRice_) {
		float currentBound = 0.0f;
		for (const auto& data : boundFriedRice_->GetIngredients()) {
			if (data.type == type) {
				currentBound = data.amount;
				break;
			}
		}

		float currentParam = 0.0f;
		for (const auto& data : parameters_.addedIngredients) {
			if (data.type == type) {
				currentParam = data.amount;
				break;
			}
		}

		float expectedTotal = currentParam + amount;
		if (currentBound < expectedTotal) {
			boundFriedRice_->AddIngredient(type, expectedTotal - currentBound);
		}
	}

	std::string name = GetIngredientTypeName(type);
	AddIngredient(name, amount);

	// CookingFriedRice互換の履歴に登録
	auto it = std::find_if(
		parameters_.addedIngredients.begin(),
		parameters_.addedIngredients.end(),
		[type](const IngredientData& data) {
			return data.type == type;
		});

	if (it != parameters_.addedIngredients.end()) {
		it->amount += amount;
	} else {
		parameters_.addedIngredients.push_back({ type, amount });
	}
}

void CookingSystem::AddIngredient(const std::string& name, float amount)
{
	if (amount <= 0.0f) return;

	// JSONに設定がなければデフォルト値が自動で返却される
	auto bonus = config_.GetIngredientBonus(name);

	// 米が入っている場合のみ、炒飯パラメータ（旨味・香り・水分）を加算
	if (parameters_.riceAmount > 0.0f) {
		parameters_.umami += bonus.umami * amount;
		parameters_.aroma += bonus.aroma * amount;
		parameters_.moisture += bonus.moisture * amount;
	}

	// 冷たい具材投入による温度低下
	float cooling = (bonus.volume * amount) * kIngredientCoolingFactor;
	parameters_.temperature = std::max(config_.roomTemperature, parameters_.temperature - cooling);

	parameters_.addedIngredientNames.push_back(name);
	parameters_.ClampAll();

	PlayIngredientSplashVFX(amount);
}

void CookingSystem::AddIngredient(const Ingredient& ingredient)
{
	// 米が入っている場合のみ、炒飯パラメータを加算
	if (parameters_.riceAmount > 0.0f) {
		parameters_.umami += ingredient.umamiBonus;
		parameters_.aroma += ingredient.aromaBonus;
		parameters_.moisture += ingredient.moistureBonus;
	}

	float cooling = ingredient.volumeBonus * kIngredientCoolingFactor;
	parameters_.temperature = std::max(config_.roomTemperature, parameters_.temperature - cooling);

	parameters_.addedIngredientNames.push_back(ingredient.name);
	parameters_.ClampAll();

	PlayIngredientSplashVFX(1.0f);
}

void CookingSystem::BindFriedRice(CookingFriedRice* friedRice)
{
	boundFriedRice_ = friedRice;
	if (boundFriedRice_) {
		// バインド先の初期状態（通常0g・具材なし）と完全同期
		parameters_.riceAmount = 0.0f;
		parameters_.volume = 0.0f;
		parameters_.moisture = 0.0f;
		parameters_.fluffiness = 0.0f;
		parameters_.aroma = 0.0f;
		parameters_.umami = 0.0f;
		parameters_.burnt = 0.0f;
		parameters_.addedIngredients.clear();
		parameters_.addedIngredientNames.clear();
		SyncWithFriedRice(*boundFriedRice_);
	}
}

void CookingSystem::SyncWithFriedRice(const CookingFriedRice& friedRice)
{
	// 米の同期
	float deltaRice = friedRice.GetRiceAmount() - parameters_.riceAmount;
	if (deltaRice > 0.0f) {
		AddRice(deltaRice);
	}

	// 具材の同期
	for (const auto& ing : friedRice.GetIngredients()) {
		float currentAmount = 0.0f;
		auto it = std::find_if(
			parameters_.addedIngredients.begin(),
			parameters_.addedIngredients.end(),
			[&](const IngredientData& data) {
				return data.type == ing.type;
			});
		if (it != parameters_.addedIngredients.end()) {
			currentAmount = it->amount;
		}

		float deltaAmount = ing.amount - currentAmount;
		if (deltaAmount > 0.0f) {
			AddIngredient(ing.type, deltaAmount);
		}
	}
}

void CookingSystem::UpdateHeat(float deltaTime)
{
	// 調理モード（中華レンジ前にいる）かつコンロ点火中で加熱
	isHeating_ = heatSource_.IsActive() && isCookingMode_;

	if (isHeating_) {
		float targetTemp = config_.targetMaxTemperature;
		float heatOutput = config_.heatOutput;

		// 目標温度へ向けて上昇
		if (parameters_.temperature < targetTemp) {
			float rate = (targetTemp - parameters_.temperature) / targetTemp;
			parameters_.temperature += heatOutput * (0.3f + 0.7f * rate) * deltaTime;
		}

		// 鍋を振らずに火に当て続けている時間を計測
		heatExposureTimer_ += deltaTime;
	} else {
		// 火元から離れている時は自然冷却
		heatExposureTimer_ = 0.0f;
		if (parameters_.temperature > config_.roomTemperature) {
			float tempDiff = parameters_.temperature - config_.roomTemperature;
			parameters_.temperature -= (config_.naturalCoolingRate + tempDiff * config_.tempDiffCoolingCoeff) * deltaTime;
			if (parameters_.temperature < config_.roomTemperature) {
				parameters_.temperature = config_.roomTemperature;
			}
		}
	}
}

void CookingSystem::UpdateMoistureAndBurnt(float deltaTime, bool isWokShaking)
{
	if (isWokShaking) {
		heatExposureTimer_ = 0.0f;
	}

	// 水分蒸発処理：
	// 100℃以上で蒸発。温度上昇による蒸発量の急増を抑えるため sqrt で緩やかにスケーリング。
	// 加熱中はしっかり蒸発し、余熱時（!isHeating_）は微量（加熱中の約15%）だけ飛ぶ
	if (parameters_.temperature >= 100.0f && parameters_.moisture > 0.0f) {
		float tempFactor = std::sqrt(parameters_.temperature - 90.0f);
		float coeff = isHeating_ ? config_.evapRateCoeff : (config_.evapRateCoeff * config_.residualEvapMultiplier);
		float evapRate = tempFactor * coeff;

		parameters_.moisture -= evapRate * deltaTime;
		if (parameters_.moisture < 0.0f) {
			parameters_.moisture = 0.0f;
		}
	}

	// 焦げの進行判定：
	// 高温で水分が少なく、かつ一定時間振らずに火元で放置された場合
	if (isHeating_ && parameters_.temperature >= config_.burnStartTemp && parameters_.moisture <= config_.burnMaxMoisture) {
		if (heatExposureTimer_ > config_.burnGraceTime) {
			float burnRate = (heatExposureTimer_ - config_.burnGraceTime) * config_.burnRateCoeff;
			parameters_.burnt += burnRate * deltaTime;

			// 焦げると香りが悪くなり、パラパラ度も劣化
			if (parameters_.burnt > kBurntDegradationThreshold) {
				parameters_.aroma = std::max(0.0f, parameters_.aroma - kBurntAromaPenaltyRate * deltaTime);
				parameters_.fluffiness = std::max(0.0f, parameters_.fluffiness - kBurntFluffinessPenaltyRate * deltaTime);
			}
		}
	}
}

void CookingSystem::UpdateAroma(float deltaTime)
{
	// 香りは時間経過とともに大気中へゆっくり拡散・減衰（ただし動物を引き寄せるチャンス）
	if (parameters_.aroma > 0.0f) {
		parameters_.aroma -= config_.aromaDecayRate * deltaTime;
		if (parameters_.aroma < 0.0f) {
			parameters_.aroma = 0.0f;
		}
	}
}

void CookingSystem::InitializeAudio()
{
	stoveSe_ = LGF::Audio(ResolveSoundPath("ChineseRangeSE.mp3"));
	stoveSe_.SetLoop(true);

	cookingSe_ = LGF::Audio(ResolveSoundPath("CookingSE.mp3"));
	cookingSe_.SetLoop(true);

	shakeSe_ = LGF::Audio(ResolveSoundPath("nabefuri.mp3"));
	shakeSe_.SetLoop(false);
}

void CookingSystem::StopAllAudio()
{
	stoveSe_.Stop();
	cookingSe_.Stop();
	shakeSe_.Stop();
}

void CookingSystem::UpdateAudio()
{
	if (!config_.seEnabled || isDebugPause_) {
		if (stoveSe_.IsPlaying()) stoveSe_.Pause();
		if (cookingSe_.IsPlaying()) cookingSe_.Pause();
		return;
	}

	// 1. 中華レンジ燃焼音（ChineseRangeSE.mp3）
	if (heatSource_.IsActive()) {
		float attenuation = 1.0f;
		if (!isCookingMode_) {
			if (boundWok_) {
				const auto& wokPos = boundWok_->GetPosition();
				const auto& stovePos = heatSource_.GetPosition();
				float dx = wokPos.x - stovePos.x;
				float dz = wokPos.z - stovePos.z;
				float dist = std::sqrt(dx * dx + dz * dz);
				constexpr float kMinDist = 2.0f;
				constexpr float kMaxDist = 35.0f;
				attenuation = 1.0f - std::clamp((dist - kMinDist) / (kMaxDist - kMinDist), 0.0f, 1.0f);
			} else {
				attenuation = 0.25f;
			}
		}

		float vol = std::clamp(config_.seMasterVolume * config_.seStoveVolume * attenuation, 0.0f, 1.0f);
		if (vol > 0.005f) {
			stoveSe_.SetVolume(vol);
			stoveSe_.Play();
		} else if (stoveSe_.IsPlaying()) {
			stoveSe_.Pause();
		}
	} else {
		if (stoveSe_.IsPlaying()) {
			stoveSe_.Pause();
		}
	}

	// 2. 炒飯の炒め音（CookingSE.mp3）
	if (IsSizzling()) {
		float tempFactor = std::clamp((parameters_.temperature - 60.0f) / 70.0f, 0.35f, 1.0f);
		float moistFactor = (parameters_.moisture >= 5.0f || ladleStirStrength_ > 0.05f) ? 1.0f : 0.65f;
		float vol = std::clamp(config_.seMasterVolume * config_.seCookingVolume * tempFactor * moistFactor, 0.0f, 1.0f);
		cookingSe_.SetVolume(vol);
		cookingSe_.Play();
	} else {
		if (cookingSe_.IsPlaying()) {
			cookingSe_.Pause();
		}
	}
}

void CookingSystem::PlayShakeSE(float intensity)
{
	if (!config_.seEnabled || !shakeSe_.IsValid()) {
		return;
	}

	// Strong(デフォルト1.5)を1.0基準に正規化し、聴感上で弱・中・強が明確に分かれる2次カーブにする
	// Weak(0.5)->約0.24, Medium(1.0)->約0.53, Strong(1.5)->1.00
	float maxCoeff = std::max(config_.strengthStrongCoeff, 0.01f);
	float t = std::clamp(intensity / maxCoeff, 0.0f, 1.0f);
	float strengthFactor = std::clamp(0.15f + 0.85f * (t * t), 0.15f, 1.0f);

	float vol = std::clamp(config_.seMasterVolume * config_.seShakeVolume * strengthFactor, 0.0f, 1.0f);
	shakeSe_.Stop();
	shakeSe_.SetVolume(vol);
	shakeSe_.Play();
}

void CookingSystem::InitializeVFX()
{
	stoveFireEffect_ = effectWorld_.Load(ResolveEffectPath("StoveFire.efkefc"));
	steamEffect_ = effectWorld_.Load(ResolveEffectPath("CookingSteam.efkefc"));
	smokeEffect_ = effectWorld_.Load(ResolveEffectPath("CookingSmoke.efkefc"));
	shakeSparkEffect_ = effectWorld_.Load(ResolveEffectPath("WokShakeSpark.efkefc"));
	ingredientSplashEffect_ = effectWorld_.Load(ResolveEffectPath("IngredientSplash.efkefc"));
	envEffect_ = effectWorld_.Load(ResolveEffectPath("env.efkefc"));
}

void CookingSystem::StopAllVFX()
{
	effectWorld_.Clear();
	stoveFireHandle_ = {};
	steamHandle_ = {};
	smokeHandle_ = {};
	shakeSparkHandle_ = {};
	ingredientSplashHandle_ = {};
	envHandle_ = {};
	currentSteamIntensity_ = 0.0f;
}

void CookingSystem::UpdateVFX(float deltaTime)
{
	if (!config_.vfxEnabled) {
		if (effectWorld_.IsPlaying(stoveFireHandle_)) effectWorld_.Stop(stoveFireHandle_);
		if (effectWorld_.IsPlaying(steamHandle_)) effectWorld_.Stop(steamHandle_);
		if (effectWorld_.IsPlaying(smokeHandle_)) effectWorld_.Stop(smokeHandle_);
		if (effectWorld_.IsPlaying(envHandle_)) effectWorld_.Stop(envHandle_);
		effectWorld_.Update(deltaTime);
		return;
	}

	const LGF::Vector3 stoveBase = heatSource_.GetPosition();
	const LGF::Vector3 wokBase = boundWok_
		? boundWok_->GetPosition()
		: (stoveBase + LGF::Vector3{ 0.0f, 2.5f, 0.0f });

	// 1. 中華レンジのバーナー豪火（StoveFire.efkefc）
	if (heatSource_.IsActive() && stoveFireEffect_.IsValid() && config_.vfxStoveFireScale > 0.01f) {
		float s = config_.vfxStoveFireScale;
		LGF::Transform3D tf{
			.scale = { s, s, s },
			.translation = stoveBase + LGF::Vector3{ 0.0f, config_.vfxStoveOffsetY, 0.0f },
		};
		if (!effectWorld_.IsPlaying(stoveFireHandle_)) {
			stoveFireHandle_ = effectWorld_.Play(stoveFireEffect_, tf);
		} else {
			effectWorld_.SetTransform(stoveFireHandle_, tf);
		}
	} else if (effectWorld_.IsPlaying(stoveFireHandle_)) {
		effectWorld_.Stop(stoveFireHandle_);
	}

	// 盛り付けた後は空になった鍋から湯気と煙を出さない
	const bool isPlated = boundFriedRice_ && boundFriedRice_->GetState() == FriedRiceState::Completed;

	// 2. 鍋から立ち上る白い湯気（CookingSteam.efkefc）
	float targetSteam = isPlated ? 0.0f : GetSteamIntensity();
	// 水分が切れた時・温度が下がった時も一瞬で消えず、余韻を残して滑らかにフェードアウト（立ち上がりは速く、消える時はゆっくり）
	float steamFadeSpeed = (targetSteam < currentSteamIntensity_) ? 1.8f : 5.0f;
	currentSteamIntensity_ += (targetSteam - currentSteamIntensity_) * std::clamp(deltaTime * steamFadeSpeed, 0.0f, 1.0f);

	if (currentSteamIntensity_ > 0.03f && steamEffect_.IsValid() && config_.vfxSteamScale > 0.01f) {
		float s = config_.vfxSteamScale * (0.35f + 0.75f * currentSteamIntensity_);
		LGF::Transform3D tf{
			.scale = { s, s, s },
			.translation = wokBase + LGF::Vector3{ 0.0f, config_.vfxWokOffsetY, 0.0f },
		};
		if (!effectWorld_.IsPlaying(steamHandle_)) {
			steamHandle_ = effectWorld_.Play(steamEffect_, tf);
		} else {
			effectWorld_.SetTransform(steamHandle_, tf);
		}
	} else if (effectWorld_.IsPlaying(steamHandle_)) {
		effectWorld_.Stop(steamHandle_);
	}

	// 3. 焦げ警告・焦げ黒煙（CookingSmoke.efkefc）
	float smoke = isPlated ? 0.0f : GetSmokeIntensity();
	if (smoke > 0.05f && smokeEffect_.IsValid() && config_.vfxSmokeScale > 0.01f) {
		float s = config_.vfxSmokeScale * (0.55f + 0.65f * smoke);
		LGF::Transform3D tf{
			.scale = { s, s, s },
			.translation = wokBase + LGF::Vector3{ 0.0f, config_.vfxWokOffsetY + 0.05f, 0.0f },
		};
		if (!effectWorld_.IsPlaying(smokeHandle_)) {
			smokeHandle_ = effectWorld_.Play(smokeEffect_, tf);
		} else {
			effectWorld_.SetTransform(smokeHandle_, tf);
		}
	} else if (effectWorld_.IsPlaying(smokeHandle_)) {
		effectWorld_.Stop(smokeHandle_);
	}

	// 4. 環境エフェクト（env.efkefc）
	if (envEffect_.IsValid() /*&& config_.vfxEnvScale > 0.01f*/)
	{
		float s = 1.0f/*config_.vfxEnvScale*/;
		LGF::Transform3D tf{
			.scale = { s, s, s },
			.translation = LGF::Vector3{ 0.0f, 0.0f, 0.0f },
		};
		if (!effectWorld_.IsPlaying(envHandle_))
		{
			envHandle_ = effectWorld_.Play(envEffect_, tf);
		}
		else
		{
			effectWorld_.SetTransform(envHandle_, tf);
		}
	}
	else if (effectWorld_.IsPlaying(envHandle_))
	{
		effectWorld_.Stop(envHandle_);
	}

	effectWorld_.Update(deltaTime);
}

void CookingSystem::PlayShakeVFX(float intensity)
{
	if (!config_.vfxEnabled || !shakeSparkEffect_.IsValid() || config_.vfxShakeSparkScale <= 0.01f) {
		return;
	}

	float maxCoeff = std::max(config_.strengthStrongCoeff, 0.01f);
	float t = std::clamp(intensity / maxCoeff, 0.0f, 1.0f);
	float s = config_.vfxShakeSparkScale * (0.60f + 0.70f * t);

	const LGF::Vector3 wokBase = boundWok_
		? boundWok_->GetPosition()
		: (heatSource_.GetPosition() + LGF::Vector3{ 0.0f, 2.5f, 0.0f });

	shakeSparkHandle_ = effectWorld_.Play(
		shakeSparkEffect_,
		LGF::Transform3D{
			.scale = { s, s, s },
			.translation = wokBase + LGF::Vector3{ 0.0f, config_.vfxWokOffsetY, 0.0f },
		});
}

void CookingSystem::PlayIngredientSplashVFX(float intensity)
{
	if (!config_.vfxEnabled || !ingredientSplashEffect_.IsValid() || config_.vfxIngredientSplashScale <= 0.01f) {
		return;
	}

	float amountFactor = std::clamp(intensity, 0.5f, 1.5f);
	float tempFactor = std::clamp((parameters_.temperature - config_.roomTemperature) / 150.0f, 0.0f, 1.0f);
	float s = config_.vfxIngredientSplashScale * (0.70f + 0.50f * tempFactor) * (0.75f + 0.25f * amountFactor);

	const LGF::Vector3 wokBase = boundWok_
		? boundWok_->GetPosition()
		: (heatSource_.GetPosition() + LGF::Vector3{ 0.0f, 2.5f, 0.0f });

	ingredientSplashHandle_ = effectWorld_.Play(
		ingredientSplashEffect_,
		LGF::Transform3D{
			.scale = { s, s, s },
			.translation = wokBase + LGF::Vector3{ 0.0f, config_.vfxWokOffsetY, 0.0f },
		});
}

float CookingSystem::GetSteamIntensity() const
{
	// 100℃未満、または水分が完全にゼロの場合は湯気が出ない
	if (parameters_.temperature < 100.0f || parameters_.moisture <= 0.0f) {
		return 0.0f;
	}

	// 温度に応じたベース強度 (100℃～200℃で 0.2～1.0)
	float tempFactor = std::clamp((parameters_.temperature - 100.0f) / 100.0f, 0.0f, 1.0f);
	float base = 0.2f + 0.8f * tempFactor;

	// 水分量によるスケール (水分が多いと濃く、乾いてくると薄くなる)
	float moistureFactor = std::clamp(parameters_.moisture / 25.0f, 0.1f, 1.0f);

	// 余熱時（火元から離れている時）は微量の湯気
	float stateMultiplier = isHeating_ ? 1.0f : config_.residualEvapMultiplier;

	return std::clamp(base * moistureFactor * stateMultiplier, 0.0f, 1.0f);
}

float CookingSystem::GetSmokeIntensity() const
{
	// 焦げ（burnt）が発生している場合は黒煙
	float burntSmoke = std::clamp(parameters_.burnt / 40.0f, 0.0f, 1.0f);

	// 焦げ猶予を超えて放置されているときの立ち上る煙
	float alertSmoke = 0.0f;
	if (isHeating_ && heatExposureTimer_ > config_.burnGraceTime && parameters_.temperature >= config_.burnStartTemp) {
		alertSmoke = std::clamp((heatExposureTimer_ - config_.burnGraceTime) / 3.0f, 0.0f, 1.0f);
	}

	return std::max(burntSmoke, alertSmoke);
}

bool CookingSystem::IsSizzling() const
{
	// 加熱中で、米が入っており、鍋が温まっていれば炒め音が鳴る
	return isHeating_ && (parameters_.riceAmount > 0.0f) && (parameters_.temperature >= 60.0f);
}

bool CookingSystem::IsBurningAlert() const
{
	// 焦げ始め直前〜焦げ進行中の警告音
	return isHeating_ && (heatExposureTimer_ > config_.burnGraceTime * 0.8f) && (parameters_.temperature >= config_.burnStartTemp);
}

float CookingSystem::GetBurntRatio() const
{
	float failThreshold = std::max(config_.judge.burntFailThreshold, 1.0f);
	return std::clamp(parameters_.burnt / failThreshold, 0.0f, 1.0f);
}

float CookingSystem::GetGoldenCookRatio() const
{
	if (parameters_.riceAmount <= 0.0f) {
		return 0.0f;
	}
	float fluff = std::clamp(parameters_.fluffiness / 100.0f, 0.0f, 1.0f);
	float umami = std::clamp(parameters_.umami / 100.0f, 0.0f, 1.0f);
	return std::clamp(fluff * 0.7f + umami * 0.3f, 0.0f, 1.0f);
}

bool CookingSystem::IsInGoldenZone() const
{
	return (parameters_.riceAmount > 0.0f)
		&& (parameters_.temperature >= config_.goldenZoneTempMin)
		&& (parameters_.moisture >= config_.goldenZoneMoistMin)
		&& (parameters_.moisture <= config_.goldenZoneMoistMax);
}

// =========================================================
// ImGui デバッグ描画
// =========================================================

void CookingSystem::DrawImGuiDebug()
{
	if (ImGui::Begin("Cooking System Debug"))
	{
		DrawImGuiStatus();
		ImGui::Separator();
		DrawImGuiStove();
		ImGui::Separator();
		DrawImGuiTuningConfig();
		ImGui::Separator();
		DrawImGuiActions();
		ImGui::Separator();
		DrawImGuiJudgePreview();
	}
	ImGui::End();
}

void CookingSystem::DrawImGuiStatus()
{
	// 色付きプログレスバーを描画するヘルパー
	auto ColoredProgressBar = [](float fraction, const char* overlay, const ImVec4& color)
		{
			ImGui::PushStyleColor(ImGuiCol_PlotHistogram, color);
			ImGui::ProgressBar(fraction, ImVec2(-1, 0), overlay);
			ImGui::PopStyleColor();
		};

	ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "=== 5 Major Parameters ===");
	ColoredProgressBar(parameters_.fluffiness / 100.0f, "Fluffiness", ImVec4(0.85f, 0.78f, 0.45f, 1.0f));
	ColoredProgressBar(parameters_.aroma / 100.0f, "Aroma", ImVec4(0.90f, 0.55f, 0.15f, 1.0f));
	ColoredProgressBar(parameters_.volume / 100.0f, "Volume", ImVec4(0.30f, 0.72f, 0.40f, 1.0f));
	ColoredProgressBar(parameters_.umami / 100.0f, "Umami", ImVec4(0.78f, 0.25f, 0.30f, 1.0f));
	ColoredProgressBar(parameters_.temperature / 300.0f, "Temperature", ImVec4(0.92f, 0.28f, 0.15f, 1.0f));

	ImGui::Separator();
	ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "=== Simulation Sub-Parameters ===");
	ColoredProgressBar(parameters_.moisture / 100.0f, "Moisture", ImVec4(0.15f, 0.55f, 0.85f, 1.0f));
	ColoredProgressBar(parameters_.burnt / 100.0f, "Burnt (Char)", ImVec4(0.32f, 0.20f, 0.18f, 1.0f));

	ImGui::Text("Rice Amount: %.1f g", parameters_.riceAmount);
	if (!parameters_.addedIngredients.empty()) {
		ImGui::Text("Added Ingredients:");
		for (const auto& ing : parameters_.addedIngredients) {
			ImGui::BulletText("%s: %.1f", GetIngredientTypeName(ing.type).c_str(), ing.amount);
		}
	} else {
		ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "Added Ingredients: None");
	}
	ImGui::Text("Heat Exposure Timer: %.2f sec (Grace: %.1f sec)", heatExposureTimer_, config_.burnGraceTime);
	ImGui::Text("Aroma Level: [Lv.%d / 5] (Aroma: %.1f)", GetAromaLevel(), parameters_.aroma);

	// VFX/SE状態
	ImGui::Text("VFX Steam: %.2f | Smoke: %.2f", GetSteamIntensity(), GetSmokeIntensity());
	ImGui::Text("Visual: Golden[%.2f] Burnt[%.2f] GoldenZone[%s]",
		GetGoldenCookRatio(), GetBurntRatio(), IsInGoldenZone() ? "YES" : "NO");
	ImGui::Text("SE Stove: [%s] | Cooking: [%s] | Burning Alert: [%s]",
		stoveSe_.IsPlaying() ? "PLAYING" : "off",
		cookingSe_.IsPlaying() ? "PLAYING" : "off",
		IsBurningAlert() ? "ALERT!" : "off");
}

void CookingSystem::DrawImGuiStove()
{
	ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "=== Stove (Heat Source) ===");
	ImGui::Text("Heating State: [%s]", isHeating_ ? "HEATING (ON)" : "Off / Away");

	if (!boundFriedRice_) {
		ImGui::Checkbox("Cooking Mode (In Front of Stove)", &isCookingMode_);
		ImGui::SameLine();
		bool stoveActive = IsStoveActive();
		if (ImGui::Checkbox("Stove Fire (Active)", &stoveActive)) {
			heatSource_.SetActive(stoveActive);
		}
	}

	auto pos = heatSource_.GetPosition();
	if (ImGui::DragFloat3("Stove Position", &pos.x, 0.05f)) {
		heatSource_.SetPosition(pos);
	}
}

void CookingSystem::DrawImGuiTuningConfig()
{
	if (ImGui::CollapsingHeader("Cooking Tuning Config (External JSON & Balance)"))
	{
		ImGui::TextColored(ImVec4(0.2f, 1.0f, 0.4f, 1.0f), "[File Management]");
		if (ImGui::Button("Save to JSON")) {
			config_.SaveToFile();
		}
		ImGui::SameLine();
		if (ImGui::Button("Reload from JSON")) {
			config_.LoadFromFile();
		}
		ImGui::SameLine();
		if (ImGui::Button("Reset to Defaults")) {
			config_.ResetToDefault();
		}

		// 1. 熱・温度
		if (ImGui::TreeNode("1. Heat & Temperature")) {
			ImGui::DragFloat("Heat Output (degC/s)", &config_.heatOutput, 0.5f, 0.0f, 100.0f, "%.1f");
			ImGui::DragFloat("Target Max Temp (degC)", &config_.targetMaxTemperature, 1.0f, 100.0f, 400.0f, "%.1f");
			ImGui::DragFloat("Natural Cooling Rate", &config_.naturalCoolingRate, 0.1f, 0.0f, 20.0f, "%.2f");
			ImGui::DragFloat("Room Temp (degC)", &config_.roomTemperature, 0.5f, 0.0f, 50.0f, "%.1f");
			ImGui::DragFloat("Temp Diff Cooling Coeff", &config_.tempDiffCoolingCoeff, 0.001f, 0.0f, 0.1f, "%.4f");
			ImGui::TreePop();
		}

		// 2. 水分・焦げ
		if (ImGui::TreeNode("2. Moisture & Burnt")) {
			ImGui::DragFloat("Evap Rate Coeff", &config_.evapRateCoeff, 0.01f, 0.0f, 2.0f, "%.3f");
			ImGui::DragFloat("Residual Evap Mult", &config_.residualEvapMultiplier, 0.01f, 0.0f, 1.0f, "%.2f");
			ImGui::DragFloat("Burn Start Temp (degC)", &config_.burnStartTemp, 1.0f, 100.0f, 300.0f, "%.1f");
			ImGui::DragFloat("Burn Max Moisture (%)", &config_.burnMaxMoisture, 0.5f, 0.0f, 50.0f, "%.1f");
			ImGui::DragFloat("Burn Grace Time (s)", &config_.burnGraceTime, 0.2f, 0.0f, 30.0f, "%.1f");
			ImGui::DragFloat("Burn Rate Coeff", &config_.burnRateCoeff, 0.1f, 0.0f, 10.0f, "%.2f");
			ImGui::TreePop();
		}

		// 3. 鍋振り
		if (ImGui::TreeNode("3. Wok Shake Dynamics")) {
			ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.2f, 1.0f), "[Vertical Shake (Aori)]");
			ImGui::DragFloat("Fluffiness Up (Vert)", &config_.shakeFluffinessVertical, 0.1f, 0.0f, 20.0f, "%.2f");
			ImGui::DragFloat("Aroma Up (Vert)", &config_.shakeAromaVertical, 0.1f, 0.0f, 20.0f, "%.2f");
			ImGui::DragFloat("Moisture Loss (Vert)", &config_.shakeMoistureLossVertical, 0.05f, 0.0f, 10.0f, "%.2f");
			ImGui::DragFloat("Cooling (Vert degC)", &config_.shakeCoolingVertical, 0.5f, 0.0f, 50.0f, "%.1f");

			ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.2f, 1.0f), "[Horizontal Shake (Mawashi)]");
			ImGui::DragFloat("Umami Up (Hori)", &config_.shakeUmamiHorizontal, 0.1f, 0.0f, 20.0f, "%.2f");
			ImGui::DragFloat("Fluffiness Up (Hori)", &config_.shakeFluffinessHorizontal, 0.1f, 0.0f, 20.0f, "%.2f");
			ImGui::DragFloat("Cooling (Hori degC)", &config_.shakeCoolingHorizontal, 0.5f, 0.0f, 50.0f, "%.1f");

			ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.2f, 1.0f), "[Golden Zone]");
			ImGui::DragFloat("Golden Temp Min", &config_.goldenZoneTempMin, 1.0f, 50.0f, 250.0f, "%.1f");
			ImGui::DragFloat("Golden Moist Min", &config_.goldenZoneMoistMin, 0.5f, 0.0f, 50.0f, "%.1f");
			ImGui::DragFloat("Golden Moist Max", &config_.goldenZoneMoistMax, 0.5f, 10.0f, 80.0f, "%.1f");
			ImGui::DragFloat("Golden Efficiency", &config_.goldenZoneEfficiency, 0.05f, 0.5f, 3.0f, "%.2f");
			ImGui::DragFloat("Wet Efficiency", &config_.wetZoneEfficiency, 0.05f, 0.1f, 1.5f, "%.2f");
			ImGui::DragFloat("Dry Efficiency", &config_.dryZoneEfficiency, 0.05f, 0.05f, 1.5f, "%.2f");

			ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.2f, 1.0f), "[Strength Scale]");
			ImGui::DragFloat("Weak Coeff", &config_.strengthWeakCoeff, 0.05f, 0.1f, 2.0f, "%.2f");
			ImGui::DragFloat("Medium Coeff", &config_.strengthMediumCoeff, 0.05f, 0.1f, 3.0f, "%.2f");
			ImGui::DragFloat("Strong Coeff", &config_.strengthStrongCoeff, 0.05f, 0.1f, 5.0f, "%.2f");
			ImGui::TreePop();
		}

		// 4. おたま
		if (ImGui::TreeNode("4. Ladle Stir Dynamics")) {
			ImGui::DragFloat("Ladle Umami Rate (/s)", &config_.ladleUmamiRate, 0.1f, 0.0f, 20.0f, "%.2f");
			ImGui::DragFloat("Ladle Fluffiness Rate (/s)", &config_.ladleFluffinessRate, 0.1f, 0.0f, 20.0f, "%.2f");
			ImGui::DragFloat("Instant Umami (Hit)", &config_.ladleStirUmamiInstant, 0.1f, 0.0f, 10.0f, "%.2f");
			ImGui::DragFloat("Instant Fluffiness (Hit)", &config_.ladleStirFluffinessInstant, 0.1f, 0.0f, 10.0f, "%.2f");
			ImGui::DragFloat("Swing Speed Scale", &config_.ladleSwingSpeedScale, 0.1f, 0.1f, 10.0f, "%.2f");
			ImGui::DragFloat("Swing Threshold", &config_.ladleSwingThreshold, 0.02f, 0.05f, 1.0f, "%.2f");
			ImGui::TreePop();
		}

		// 5. 香り・動物出現レベル
		if (ImGui::TreeNode("5. Aroma & Levels (5 Steps)")) {
			ImGui::DragFloat("Aroma Decay Rate (/s)", &config_.aromaDecayRate, 0.05f, 0.0f, 5.0f, "%.2f");
			ImGui::DragFloat("Lv1 -> Lv2 Threshold", &config_.aromaLevelThreshold1, 1.0f, 0.0f, 100.0f, "%.1f");
			ImGui::DragFloat("Lv2 -> Lv3 Threshold", &config_.aromaLevelThreshold2, 1.0f, 0.0f, 100.0f, "%.1f");
			ImGui::DragFloat("Lv3 -> Lv4 Threshold", &config_.aromaLevelThreshold3, 1.0f, 0.0f, 100.0f, "%.1f");
			ImGui::DragFloat("Lv4 -> Lv5 Threshold", &config_.aromaLevelThreshold4, 1.0f, 0.0f, 100.0f, "%.1f");
			ImGui::Text("Current Aroma Level: Lv.%d / 5", GetAromaLevel());
			ImGui::TreePop();
		}

		// 6. 初期値
		if (ImGui::TreeNode("6. Initial Dish Values")) {
			ImGui::DragFloat("Init Fluffiness", &config_.initFluffiness, 0.5f, 0.0f, 100.0f, "%.1f");
			ImGui::DragFloat("Init Aroma", &config_.initAroma, 0.5f, 0.0f, 100.0f, "%.1f");
			ImGui::DragFloat("Init Volume", &config_.initVolume, 0.5f, 0.0f, 100.0f, "%.1f");
			ImGui::DragFloat("Init Temp (degC)", &config_.initTemperature, 0.5f, 0.0f, 100.0f, "%.1f");
			ImGui::DragFloat("Init Umami", &config_.initUmami, 0.5f, 0.0f, 100.0f, "%.1f");
			ImGui::DragFloat("Init Moisture", &config_.initMoisture, 0.5f, 0.0f, 100.0f, "%.1f");
			ImGui::TreePop();
		}

		// 7. 食材ボーナス（動的マップから全食材を表示）
		if (ImGui::TreeNode("7. Ingredient Bonuses")) {
			for (auto& [name, b] : config_.ingredientBonuses) {
				std::string label = b.displayName.empty() ? name : (name + " (" + b.displayName + ")");
				if (ImGui::TreeNode(label.c_str())) {
					ImGui::DragFloat("Volume Bonus", &b.volume, 0.5f, 0.0f, 150.0f, "%.1f");
					ImGui::DragFloat("Umami Bonus", &b.umami, 0.5f, -20.0f, 50.0f, "%.1f");
					ImGui::DragFloat("Aroma Bonus", &b.aroma, 0.5f, -20.0f, 50.0f, "%.1f");
					ImGui::DragFloat("Moisture Bonus", &b.moisture, 0.5f, -20.0f, 50.0f, "%.1f");
					ImGui::TreePop();
				}
			}
			ImGui::TreePop();
		}

		// 8. 審査員配点・閾値
		if (ImGui::TreeNode("8. Judge Scoring")) {
			ImGui::DragFloat("Target Rice Amount (100% Vol)", &config_.targetRiceAmount, 5.0f, 50.0f, 500.0f, "%.0f g");
			ImGui::DragFloat("Fluffiness Weight", &config_.judge.fluffinessWeight, 0.02f, 0.0f, 1.0f, "%.2f");
			ImGui::DragFloat("Umami Weight", &config_.judge.umamiWeight, 0.02f, 0.0f, 1.0f, "%.2f");
			ImGui::DragFloat("Volume Weight", &config_.judge.volumeWeight, 0.02f, 0.0f, 1.0f, "%.2f");
			ImGui::DragFloat("Burn Penalty Threshold (%)", &config_.judge.burnPenaltyThreshold, 1.0f, 0.0f, 50.0f, "%.1f %%");
			ImGui::DragFloat("Burn Penalty Rate", &config_.judge.burnPenaltyRate, 0.1f, 0.0f, 5.0f, "%.2f");
			ImGui::DragFloat("Burnt Instant Fail (%)", &config_.judge.burntFailThreshold, 1.0f, 20.0f, 100.0f, "%.1f %%");
			ImGui::DragInt("S Rank Score", &config_.judge.scoreMasterpiece, 1, 50, 100);
			ImGui::DragInt("A Rank Score", &config_.judge.scoreDelicious, 1, 40, 95);
			ImGui::DragInt("B Rank Score", &config_.judge.scoreAcceptable, 1, 20, 80);
			ImGui::TreePop();
		}

		// 9. サウンド（SE）
		if (ImGui::TreeNode("9. Sound Effects (SE)")) {
			if (ImGui::Checkbox("SE Enabled", &config_.seEnabled)) {
				UpdateAudio();
			}
			ImGui::SliderFloat("Master Volume", &config_.seMasterVolume, 0.0f, 1.0f, "%.2f");
			ImGui::SliderFloat("Stove SE Volume", &config_.seStoveVolume, 0.0f, 1.0f, "%.2f");
			ImGui::SliderFloat("Cooking SE Volume", &config_.seCookingVolume, 0.0f, 1.0f, "%.2f");
			ImGui::SliderFloat("Shake SE Volume", &config_.seShakeVolume, 0.0f, 1.0f, "%.2f");
			ImGui::Text("Loaded: Stove[%s] Cooking[%s] Shake[%s]",
				stoveSe_.IsValid() ? "OK" : "NG",
				cookingSe_.IsValid() ? "OK" : "NG",
				shakeSe_.IsValid() ? "OK" : "NG");
			if (ImGui::Button("Test Weak")) {
				PlayShakeSE(config_.strengthWeakCoeff);
			}
			ImGui::SameLine();
			if (ImGui::Button("Test Med")) {
				PlayShakeSE(config_.strengthMediumCoeff);
			}
			ImGui::SameLine();
			if (ImGui::Button("Test Strong")) {
				PlayShakeSE(config_.strengthStrongCoeff);
			}
			ImGui::TreePop();
		}

		// 10. エフェクト（VFX / Effekseer）
		if (ImGui::TreeNode("10. Visual Effects (VFX / Effekseer)")) {
			ImGui::Checkbox("VFX Enabled", &config_.vfxEnabled);
			ImGui::SliderFloat("Stove Fire Scale", &config_.vfxStoveFireScale, 0.0f, 3.0f, "%.2f");
			ImGui::SliderFloat("Steam Scale", &config_.vfxSteamScale, 0.0f, 3.0f, "%.2f");
			ImGui::SliderFloat("Smoke Scale", &config_.vfxSmokeScale, 0.0f, 3.0f, "%.2f");
			ImGui::SliderFloat("Shake Spark Scale", &config_.vfxShakeSparkScale, 0.0f, 3.0f, "%.2f");
			ImGui::SliderFloat("Ingredient Splash Scale", &config_.vfxIngredientSplashScale, 0.0f, 3.0f, "%.2f");
			ImGui::SliderFloat("Stove Fire Offset Y", &config_.vfxStoveOffsetY, 0.0f, 4.0f, "%.2f m");
			ImGui::SliderFloat("Wok VFX Offset Y", &config_.vfxWokOffsetY, -0.5f, 1.5f, "%.2f m");
			ImGui::Text("Loaded: Fire[%s] Steam[%s] Smoke[%s] Spark[%s] Splash[%s]",
				stoveFireEffect_.IsValid() ? "OK" : "NG",
				steamEffect_.IsValid() ? "OK" : "NG",
				smokeEffect_.IsValid() ? "OK" : "NG",
				shakeSparkEffect_.IsValid() ? "OK" : "NG",
				ingredientSplashEffect_.IsValid() ? "OK" : "NG");
			if (ImGui::Button("Test Weak VFX")) {
				PlayShakeVFX(config_.strengthWeakCoeff);
			}
			ImGui::SameLine();
			if (ImGui::Button("Test Med VFX")) {
				PlayShakeVFX(config_.strengthMediumCoeff);
			}
			ImGui::SameLine();
			if (ImGui::Button("Test Strong VFX")) {
				PlayShakeVFX(config_.strengthStrongCoeff);
			}
			ImGui::SameLine();
			if (ImGui::Button("Test Splash VFX")) {
				PlayIngredientSplashVFX(1.0f);
			}
			ImGui::TreePop();
		}
	}
}

void CookingSystem::DrawImGuiActions()
{
	ImGui::TextColored(ImVec4(0.8f, 0.5f, 1.0f, 1.0f), "=== Manual Action Triggers ===");

	// 鍋振りテスト
	static int selectedDir = 1;
	static int selectedLevel = 1;
	ImGui::RadioButton("Vertical (Aori)", &selectedDir, 1);
	ImGui::SameLine();
	ImGui::RadioButton("Horizontal (Mawashi)", &selectedDir, 2);

	ImGui::RadioButton("Weak", &selectedLevel, 1);
	ImGui::SameLine();
	ImGui::RadioButton("Medium", &selectedLevel, 2);
	ImGui::SameLine();
	ImGui::RadioButton("Strong", &selectedLevel, 3);

	if (ImGui::Button("Trigger Wok Shake")) {
		WokShakeDirection dir = (selectedDir == 1) ? WokShakeDirection::Vertical : WokShakeDirection::Horizontal;
		ShakeStrengthLevel lvl = ShakeStrengthLevel::Medium;
		if (selectedLevel == 1) lvl = ShakeStrengthLevel::Weak;
		else if (selectedLevel == 3) lvl = ShakeStrengthLevel::Strong;
		OnWokShake(dir, lvl);

		// 鍋（Wok）がバインドされていればアニメーションも開始
		if (boundWok_) {
			boundWok_->TriggerShakeAnimation();
		}
	}

	ImGui::SameLine();
	if (ImGui::Button("Trigger Ladle Stir")) {
		OnLadleStir(1.0f);
	}

	// 具材追加テスト（CookingFriedRice準拠 & 米追加）
	if (ImGui::TreeNode("Add Ingredients Test")) {
		// 米の投入量指定（スライダー & クイックボタン）
		static float inputRiceAmount = 150.0f;
		ImGui::DragFloat("Rice Amount (g)", &inputRiceAmount, 10.0f, 10.0f, 1000.0f, "%.0f g");
		if (ImGui::Button("Add Specified Rice")) {
			AddRice(inputRiceAmount);
		}
		ImGui::SameLine();
		if (ImGui::Button("+50g"))  { AddRice(50.0f); }
		ImGui::SameLine();
		if (ImGui::Button("+100g")) { AddRice(100.0f); }
		ImGui::SameLine();
		if (ImGui::Button("+150g")) { AddRice(150.0f); }

		ImGui::Separator();
		// 各食材の投入量指定
		static float inputIngredientAmount = 1.0f;
		ImGui::DragFloat("Ingredient Scale", &inputIngredientAmount, 0.1f, 0.1f, 10.0f, "%.1f");
		if (ImGui::Button("Add Egg"))         AddIngredient(IngredientType::Egg, inputIngredientAmount);
		ImGui::SameLine();
		if (ImGui::Button("Add Green Onion")) AddIngredient(IngredientType::GreenOnion, inputIngredientAmount);
		ImGui::SameLine();
		if (ImGui::Button("Add Meat"))        AddIngredient(IngredientType::Meat, inputIngredientAmount);

		ImGui::TreePop();
	}

	// リセット & 一時停止
	if (ImGui::Button("Reset Dish Parameters")) {
		Reset();
	}
	ImGui::SameLine();
	ImGui::Checkbox("Pause Simulation", &isDebugPause_);
}

void CookingSystem::DrawImGuiJudgePreview()
{
	ImGui::TextColored(ImVec4(1.0f, 0.5f, 0.8f, 1.0f), "=== Judge Man Preview ===");
	auto eval = GetCurrentEvaluation();
	const char* gradeStr = "Unknown";
	ImVec4 gradeColor(1, 1, 1, 1);
	switch (eval.grade)
	{
	case CookingParameters::JudgeGrade::S_Rank:
		gradeStr = "S: S_Rank (Ultimate Fried Rice)";
		gradeColor = ImVec4(1.0f, 0.84f, 0.0f, 1.0f);
		break;
	case CookingParameters::JudgeGrade::A_Rank:
		gradeStr = "A: A_Rank (Splendid)";
		gradeColor = ImVec4(0.2f, 1.0f, 0.4f, 1.0f);
		break;
	case CookingParameters::JudgeGrade::B_Rank:
		gradeStr = "B: B_Rank (Passing)";
		gradeColor = ImVec4(0.4f, 0.8f, 1.0f, 1.0f);
		break;
	case CookingParameters::JudgeGrade::C_Rank:
		gradeStr = "C: C_Rank (Failed)";
		gradeColor = ImVec4(1.0f, 0.2f, 0.2f, 1.0f);
		break;
	}

	ImGui::TextColored(gradeColor, "Rank: %s", gradeStr);
	ImGui::Text("Total Score: %d / 100", eval.totalScore);
	ImGui::TextWrapped("Comment: \"%s\"", eval.commentEn.c_str());

	// 5軸レーダーチャートプレビュー
	auto radar = eval.radarChart;
	ImGui::Text("Radar: Fluff[%.2f] Aroma[%.2f] Vol[%.2f] Temp[%.2f] Umami[%.2f] (Avg: %.2f)",
		radar.fluffiness, radar.aroma, radar.volume, radar.temperature, radar.umami, radar.GetAverage());
}
