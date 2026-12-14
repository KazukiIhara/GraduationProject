#include "GamePlayScene.h"

#include <imgui.h>
#include "Windows.h"

#include "LGF/Input.h"
#include "LGF/System.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <unordered_set>

#include "AppMath/AppMath.h"
#include "Collision/CollisionManager.h"
#include "Input/XboxController.h"
#include "DebugDraw/DebugDraw.h"
#include "Animals/SetUp/DropFoodManager.h"
#include "Animals/Inventory/PlayerInventory.h"

using namespace LGF;

namespace {

constexpr Vector3 kCookingCameraTarget = {0.0f, 2.02f, 0.0f}; // 調理画面の中心
constexpr float kCookingCameraPitch = 0.93f; // ラジアン
constexpr float kCookingCameraDistance = 4.08f;

Physics::PhysicsWorldSettings MakePhysicsWorldSettings() {
	Physics::PhysicsWorldSettings settings{};
	settings.worldBounds = {
	    .min = {-100.0f, -10.0f, -100.0f},
	    .max = {100.0f,  20.0f,  100.0f },
	};
	settings.substepCount = 8u;
	settings.solverIterationCount = 8u;
	settings.maximumParticleCount = 4096u;
	settings.maximumColliderCount = 256u;
	settings.maximumParticleCommandCount = 16384u;
	settings.linearDamping = 0.2f;
	return settings;
}

#ifdef _DEBUG
void TextBoolColored(const char* label, bool value, const char* trueText = "true", const char* falseText = "false") {
	ImGui::Text("%s :", label);
	ImGui::SameLine();

	// true = 赤文字、false = 青文字
	const ImVec4 color = value ? ImVec4(1.0f, 0.25f, 0.25f, 1.0f) : ImVec4(0.25f, 0.6f, 1.0f, 1.0f);

	ImGui::PushStyleColor(ImGuiCol_Text, color);
	ImGui::Text("%s", value ? trueText : falseText);
	ImGui::PopStyleColor();
}
#endif

std::filesystem::path ResolveCombatEffectPath(const char* fileName) {
	std::filesystem::path p1 = std::filesystem::path("../Assets/Effects/Effekseer") / fileName;
	if (std::filesystem::exists(p1)) {
		return p1;
	}
	return std::filesystem::path("Assets/Effects/Effekseer") / fileName;

}

} // namespace

GamePlayScene::GamePlayScene(const InitData& init)
    : IScene(init), camera_(15.0f), light_({0.5f, -1.0f, 0.35f}, Color::White, 1.5f), physicsWorld1_(MakePhysicsWorldSettings()), physicsWorld2_(MakePhysicsWorldSettings()) {

	camera_.translation = {0.0f, 7.0f, -20.0f};
	camera_.yaw = 0.0f;
	camera_.pitch = 0.3f;

#ifdef _DEBUG // デバッグ時は マウス視点操作 + カメラ追従 を切って開始
	isMouseCameraEnabled_ = false;
	isCameraFollowEnabled_ = false;
#endif

	/* コリジョンマネージャー設定 */
	auto* collisionManager = CollisionManager::GetInstance();
	// 一応クリア
	collisionManager->Clear();
	// タグの登録
	collisionManager->RegisterTag("Player");            // プレイヤー
	collisionManager->RegisterTag("Solid");             // 固体（プレイヤーとの押し戻しを行うオブジェクト）
	collisionManager->RegisterTag("InteractionSensor"); // インタラクト用センサー（プレイヤーの中華レンジ周辺でのモード切替用）
	
	collisionManager->RegisterTag("Rabbit_body");       // 兎の体
	collisionManager->RegisterTag("Rabbit_attackArea"); // 兎の攻撃判定
	collisionManager->RegisterTag("Boar_body");         // 猪の体
	collisionManager->RegisterTag("Boar_attackArea");   // 猪の攻撃判定
	collisionManager->RegisterTag("Deer_body");         // 鹿の体
	collisionManager->RegisterTag("Deer_attackArea");   // 鹿の攻撃判定

	collisionManager->RegisterTag("BoarMeet");   // 猪の攻撃判定
	collisionManager->RegisterTag("DeerMeet");         // 鹿の体
	collisionManager->RegisterTag("RabbitMeet");   // 鹿の攻撃判定

	player_ = std::make_unique<Player>(physicsWorld2_); // 炒飯と判定を取らないほうのワールドに設定（ステージオブジェクトなど）

	floorPhysicsHandle_ = physicsWorld1_.AddStaticObject(
	    Collision::AABB{
	        .min = {-20.0f, -0.5f, -20.0f},
	        .max = {20.0f,  0.0f,  20.0f },
		},
	    Physics::StaticObjectOptions{
	        .material = {.restitution = 0.05f, .friction = 0.9f},
	        .objectHandle = {1u, 1u},
	   });

	ingredientManager_ = std::make_unique<IngredientManager>(physicsWorld1_);
	cookingController_ = std::make_unique<CookingController>(physicsWorld1_, ingredientManager_->GetRiceRenderGroup());

	stageManager_ = std::make_unique<StageManager>("../Assets/Stages/stage.json", physicsWorld1_, physicsWorld2_);

	judgeManager_ = std::make_unique<JudgeManager>();

	spawnAnimals_ = std::make_unique<SpawnAnimals>();

	// 戦闘エフェクト（攻撃ヒット・敵消滅）の読み込みと消滅コールバック登録
	attackHitEffect_ = combatEffectWorld_.Load(ResolveCombatEffectPath("AttackHit_1.efkefc"));
	enemyDisappearEffect_ = combatEffectWorld_.Load(ResolveCombatEffectPath("EnemyDisappear_1.efkefc"));
	runDustEffect_ = combatEffectWorld_.Load(ResolveCombatEffectPath("RunDust.efkefc"));
	rabbitHopDustEffect_ = combatEffectWorld_.Load(ResolveCombatEffectPath("RabbitHopDust.efkefc"));
	enemyAlertEffect_ = combatEffectWorld_.Load(ResolveCombatEffectPath("EnemyAlert.efkefc"));
	dropFoodGlowEffect_ = combatEffectWorld_.Load(ResolveCombatEffectPath("DropFoodGlow.efkefc"));
	itemPickupEffect_ = combatEffectWorld_.Load(ResolveCombatEffectPath("ItemPickup.efkefc"));
	spawnAnimals_->SetOnAnimalDisappear([this](const Vector3& pos) {
		if (enemyDisappearEffect_.IsValid() && enemyDisappearEffectScale_ > 0.01f) {
			const float s = enemyDisappearEffectScale_;
			combatEffectWorld_.Play(
				enemyDisappearEffect_,
				Transform3D{
					.scale = { s, s, s },
					.translation = pos,
				});
		}
	});

	DropFoodManager::GetInstance()->Clear();
	DropFoodManager::GetInstance()->SetOnFoodPickedUp([this](const Vector3& pos) {
		if (itemPickupEffect_.IsValid() && itemPickupEffectScale_ > 0.01f) {
			const float s = itemPickupEffectScale_;
			combatEffectWorld_.Play(
				itemPickupEffect_,
				Transform3D{
					.scale = { s, s, s },
					.translation = pos,
				});
		}
	});

	uiManager_ = std::make_unique<UIManager>();
	uiManager_->Initialize();
	uiManager_->SetPlayer(player_.get());
	uiManager_->SetCookingSystem(&cookingController_->GetCookingSystem());
	uiManager_->SetJudgeMan(judgeManager_->GetJudgeMan());

	// 中華レンジの配置位置を調理システムの火元位置に同期
	cookingController_->GetCookingSystem().SetHeatSourcePosition(stageManager_->GetChineseRangePosition());

	// 食材マネージャーの炒飯モデルを調理システムに連携（バインド）
	cookingController_->GetCookingSystem().BindFriedRice(&ingredientManager_->GetCookingFriedRice());

#ifdef _DEBUG
	postProcessProfile_ = Graphics3D::CreatePostProcessProfile("Default.json");
	if (Graphics3D::IsValid(postProcessProfile_)) {
		Graphics3D::SetPostProcessProfile(postProcessProfile_);
		ApplyScreenEffectSettings();
	}
#endif
}

GamePlayScene::~GamePlayScene() {

	// シーン終了時はカーソルを表示状態に戻す（タイトル/リザルトで専用カーソルを作るなら消す）
	isCursorVisible_ = true;
	ApplyCursorVisibility(true);


	DropFoodManager::GetInstance()->Clear();
	animalDustTrackers_.clear();
	dropFoodGlowHandles_.clear();
	combatEffectWorld_.Clear();

#ifdef _DEBUG
	if (Graphics3D::IsValid(postProcessProfile_)) {
		Graphics3D::ResetPostProcessProfile();
		Graphics3D::RemovePostProcessProfile(postProcessProfile_);
	}
#endif
}

void GamePlayScene::Update() {
	if (openFeatureShowcaseCommand_.Trigger()) {
		GetData().previousScene = GetState();
		ChangeScene(SceneNames::FeatureShowcase);
		return;
	}


	/* カーソル表示状態切り替え */
	if (Key::Num3.Trigger()) {
		isCursorVisible_ = !isCursorVisible_;
		ApplyCursorVisibility(isCursorVisible_);
	}

	/* カメラ操作 */
	static bool prevCookingMode = false;
	bool currentCookingMode = player_->IsCookingMode();

	if (!player_->IsCookingMode()) {
		// 料理モード中でなければ追従カメラ
		UpdateCamera();

		// 料理モードが解除された瞬間、pitchを調整
		if (prevCookingMode && !currentCookingMode) {
			camera_.pitch = 0.3f;
		}
	} else {
		// 料理モード中はカメラ固定
		camera_.yaw = 0.0f;
		camera_.pitch = kCookingCameraPitch;
		camera_.translation = AppMath::CalculateCameraPosition(
			kCookingCameraTarget,
			kCookingCameraPitch,
			kCookingCameraDistance);
	}
	prevCookingMode = currentCookingMode;

	/* プレイヤー更新 */
	auto& cookingSystem = cookingController_->GetCookingSystem();
	player_->Update(camera_.yaw);
	UpdateStoveInput();
	// カメラの位置をプレイヤーに追従させる
	if (Key::Num1.Trigger()) { // Num1キーで有効状態切替
		isCameraFollowEnabled_ = !isCameraFollowEnabled_;
	}
	const bool useFirstPersonCameraFollow = isCameraFollowEnabled_ && !player_->IsCookingMode();
	if (useFirstPersonCameraFollow) {
		camera_.translation = player_->GetEyePosition();
	}

	/* 調理器具マネージャーの更新（プレイヤーの料理モード状態を伝達） */
	cookingController_->Update(
		player_->IsCookingMode(), 
		player_->JustEnteredCookingMode(), 
		player_->GetLeftHandWorldPosition(camera_.pitch), 
		player_->GetRightHandWorldPosition(player_->IsCookingMode() ? 0.0f : camera_.pitch),
		player_->GetRotation(),
		useFirstPersonCameraFollow,
		camera_.translation,
		camera_.yaw,
		camera_.pitch
	);
	/* 点火中は中華鍋に米を投入できる */
	if (player_->IsCookingMode() && cookingSystem.IsStoveActive()) {
		ingredientManager_->Update(cookingController_->GetWok().GetRiceSpawnPosition());
	}
	/* 物理ワールドの更新 */
	physicsWorld1_.Update(static_cast<float>(System::DeltaTime()));
	physicsWorld2_.Update(static_cast<float>(System::DeltaTime()));
	/* ステージオブジェクト管理クラスの更新 */
	stageManager_->Update();
	// 審査員マネージャーの更新（調理システムの評価結果を連動）
	judgeManager_->Update(player_.get(), camera_, &cookingSystem);
	// 敵召喚マネージャー更新
	spawnAnimals_->Update(
		player_->GetPosition(),
		{0.0f, 2.0f, 0.0f},
		!player_->IsCookingMode());

	// ドロップ食材の接近回収＆更新
	if (!player_->IsCookingMode()) {
		const Vector3& pPos = player_->GetPosition();
		const float pickupRadiusSq = dropFoodPickupRadius_ * dropFoodPickupRadius_;
		for (const auto& food : DropFoodManager::GetInstance()->GetDropFoods()) {
			if (!food || food->IsPickUp()) {
				continue;
			}
			const Vector3& fPos = food->GetPosition();
			const float dx = fPos.x - pPos.x;
			const float dz = fPos.z - pPos.z;
			if (dx * dx + dz * dz <= pickupRadiusSq) {
				food->PickUp();
			}
		}
	}
	DropFoodManager::GetInstance()->Update();


#pragma region スカイボックスの回転処理
	const float skyboxDeltatime = static_cast<float>(System::DeltaTime());
	skybox_.rotation += kSkyBoxRotationSpeed_ * skyboxDeltatime;

	if (skybox_.rotation > Math::PI) {
		skybox_.rotation -= Math::TWO_PI;
	} else if (skybox_.rotation < -Math::PI) {
		skybox_.rotation += Math::TWO_PI;
	}
#pragma endregion

	PlayerInventory::GetInstance()->Update();


#pragma region プレイヤーの攻撃時コライダー（ごちゃつくけど楽なので一旦ここで）
	#ifdef _DEBUG
	isAttackRayActiveThisFrame_ = false;
	#endif

	bool isTargetLocked = false;
	std::optional<LGF::Collision::WorldRaycastHit> hitOpt;

	if (!player_->IsCookingMode()) {
		// カメラから前方方向ベクトルを算出
		const LGF::Matrix4x4 pitchMat = Math::MakeRotateXMatrix(camera_.pitch);
		const LGF::Matrix4x4 yawMat = Math::MakeRotateYMatrix(camera_.yaw);
		const Vector3 forwardDir = Math::Normalize(Math::TransformNormal({0.0f, 0.0f, 1.0f}, pitchMat * yawMat));

		// プレイヤー基準の始点
		const Vector3 rayOrigin = isCameraFollowEnabled_ ? camera_.translation : player_->GetEyePosition();

		LGF::Collision::Ray ray{};
		ray.origin = rayOrigin;
		ray.direction = forwardDir;

		hitOpt = CollisionManager::GetInstance()->RaycastClosest(
		    ray, kRayMaxDistance, {"Rabbit_body", "Boar_body", "Deer_body"} // 判定を取るタグをここに追加（動物など）
		);

		if (hitOpt.has_value()) {
			isTargetLocked = spawnAnimals_->IsValidAnimalCollider(hitOpt->collider);
		}

		// 攻撃開始時にヒットしていればダメージを与える
		if (isTargetLocked && cookingController_->GetLadle().JustStartedAttack()) {
			spawnAnimals_->DamageAnimalByCollider(hitOpt->collider);

			bool hitAnimal = false;
			if (hitOpt.has_value()) {
				hitAnimal = spawnAnimals_->DamageAnimalByCollider(hitOpt->collider);
				if (hitAnimal && attackHitEffect_.IsValid() && attackHitEffectScale_ > 0.01f) {
					const Vector3 hitPos = rayOrigin + forwardDir * hitOpt->hit.distance;
					const float s = attackHitEffectScale_;
					combatEffectWorld_.Play(
					    attackHitEffect_, Transform3D{
					                          .scale = {s, s, s},
					                          .translation = hitPos,
                    });
				}
			}

			const auto hit2 = CollisionManager::GetInstance()->RaycastClosest(
			    ray, kRayMaxDistance, {"RabbitMeet", "BoarMeet", "DeerMeet"} // 判定を取るタグをここに追加
			);

			if (hit2.has_value()) {
				hitAnimal = DropFoodManager::GetInstance()->DropByCollider(hit2->collider);
			}

#ifdef _DEBUG
			isAttackRayActiveThisFrame_ = true;
			attackRayStart_ = rayOrigin;
			// ヒット位置があればそこまで、なければ最大距離まで線分を伸ばす
			attackRayEnd_ = hitOpt.has_value() ? (rayOrigin + forwardDir * hitOpt->hit.distance) : (rayOrigin + forwardDir * kRayMaxDistance);
			attackRayColor_ = hitOpt.has_value() ? Vector4{0.0f, 1.0f, 0.0f, 1.0f}  // ヒット時は緑
			                                     : Vector4{1.0f, 0.0f, 0.0f, 1.0f}; // 未ヒット時は赤
#endif
		}
	}

	if (uiManager_ && uiManager_->GetReticleUI()) {
		uiManager_->GetReticleUI()->SetAttackTargetLocked(isTargetLocked);
	}

#pragma endregion

	// 足元のローポリ土煙（プレイヤー）
	{
		const Vector3& playerPos = player_->GetPosition();
		bool isPlayerMoving = false;
		if (hasPrevPlayerPosition_) {
			const float dx = playerPos.x - prevPlayerPosition_.x;
			const float dz = playerPos.z - prevPlayerPosition_.z;
			isPlayerMoving = (dx * dx + dz * dz) > 0.0004f;
		}
		const bool shouldEmitPlayerDust = !player_->IsCookingMode() && (player_->IsDashing() || isPlayerMoving) && runDustEffect_.IsValid() && runDustEffectScale_ > 0.01f;

		if (shouldEmitPlayerDust) {
			const float s = player_->IsDashing() ? runDustEffectScale_ : (runDustEffectScale_ * 0.65f);
			const Transform3D tf{
			    .scale = {s, s, s},
			    .translation = {playerPos.x, std::max(0.0f, playerPos.y - 2.0f), playerPos.z},
			};
			if (!combatEffectWorld_.IsPlaying(playerRunDustHandle_)) {
				playerRunDustHandle_ = combatEffectWorld_.Play(runDustEffect_, tf);
			} else {
				combatEffectWorld_.SetTransform(playerRunDustHandle_, tf);
			}
		} else if (combatEffectWorld_.IsPlaying(playerRunDustHandle_)) {
			combatEffectWorld_.Stop(playerRunDustHandle_);
		}
		prevPlayerPosition_ = playerPos;
		hasPrevPlayerPosition_ = true;
	}

	// 足元のローポリ土煙（動物：ウサギはジャンプ踏み切り/着地、イノシシ・シカは後方土煙）
	{
		std::unordered_set<const BaseAnimal*> activeAnimals;
		for (const auto& animal : spawnAnimals_->GetAnimals()) {
			if (!animal) {
				continue;
			}
			activeAnimals.insert(animal.get());
			auto& tracker = animalDustTrackers_[animal.get()];
			const Vector3& pos = animal->GetPosition();
			const bool isRabbit = (dynamic_cast<const Rabbit*>(animal.get()) != nullptr);

			if (isRabbit) {
				if (combatEffectWorld_.IsPlaying(tracker.handle)) {
					combatEffectWorld_.Stop(tracker.handle);
				}

				const bool isAirborne = (pos.y > 2.15f);
				if (!animal->IsDead() && !animal->IsDelete() && tracker.initialized && rabbitHopDustEffect_.IsValid() && rabbitHopDustEffectScale_ > 0.01f) {
					const bool justJumped = (!tracker.wasAirborne && isAirborne);
					const bool justLanded = (tracker.wasAirborne && !isAirborne);
					if (justJumped || justLanded) {
						const float s = justLanded ? (rabbitHopDustEffectScale_ * 1.15f) : rabbitHopDustEffectScale_;
						combatEffectWorld_.Play(
						    rabbitHopDustEffect_, Transform3D{
						                              .scale = {s,     s,    s    },
						                              .translation = {pos.x, 0.0f, pos.z},
                            });
					}
				}
				tracker.wasAirborne = isAirborne;
			} else {
				bool isMoving = false;
				float dirX = 0.0f;
				float dirZ = 0.0f;
				if (tracker.initialized) {
					const float dx = pos.x - tracker.prevPosition.x;
					const float dz = pos.z - tracker.prevPosition.z;
					const float distSq = dx * dx + dz * dz;
					if (distSq > 0.0004f) {
						isMoving = true;
						const float dist = std::sqrt(distSq);
						dirX = dx / dist;
						dirZ = dz / dist;
					}
				}

				const bool shouldEmit = !animal->IsDead() && !animal->IsDelete() && isMoving && runDustEffect_.IsValid() && runDustEffectScale_ > 0.01f;

				if (shouldEmit) {
					float backOffset = 1.0f;
					if (dynamic_cast<const Boar*>(animal.get()) != nullptr) {
						backOffset = boarDustBackOffset_;
					} else if (dynamic_cast<const Deer*>(animal.get()) != nullptr) {
						backOffset = deerDustBackOffset_;
					}

					const float s = runDustEffectScale_;
					const Transform3D tf{
					    .scale = {s,                         s,    s                        },
					    .translation = {pos.x - dirX * backOffset, 0.0f, pos.z - dirZ * backOffset},
					};
					if (!combatEffectWorld_.IsPlaying(tracker.handle)) {
						tracker.handle = combatEffectWorld_.Play(runDustEffect_, tf);
					} else {
						combatEffectWorld_.SetTransform(tracker.handle, tf);
					}
				} else if (combatEffectWorld_.IsPlaying(tracker.handle)) {
					combatEffectWorld_.Stop(tracker.handle);
				}
			}

			// 攻撃予告（「！」マーク）エフェクト制御（全動物共通）
			{
				float headOffsetY = 2.5f;
				if (dynamic_cast<const Deer*>(animal.get()) != nullptr) {
					headOffsetY = 3.4f;
				} else if (dynamic_cast<const Boar*>(animal.get()) != nullptr) {
					headOffsetY = 2.4f;
				} else if (isRabbit) {
					headOffsetY = 2.2f;
				}

				const bool isAlive = (!animal->IsDead() && !animal->IsDelete());
				const bool isAnticipating = isAlive && animal->IsAnticipatingAttack();
				const float alertScale = enemyAlertEffectScale_;
				const Transform3D alertTf{
				    .scale = {alertScale, alertScale,          alertScale},
				    .translation = {pos.x,      pos.y + headOffsetY, pos.z     },
				};

				if (!tracker.wasAnticipating && isAnticipating && enemyAlertEffect_.IsValid() && enemyAlertEffectScale_ > 0.01f) {
					tracker.alertHandle = combatEffectWorld_.Play(enemyAlertEffect_, alertTf);
				}

				if (combatEffectWorld_.IsPlaying(tracker.alertHandle)) {
					if (!isAlive) {
						combatEffectWorld_.Stop(tracker.alertHandle);
					} else {
						combatEffectWorld_.SetTransform(tracker.alertHandle, alertTf);
					}
				}
				tracker.wasAnticipating = isAnticipating;
			}

			tracker.prevPosition = pos;
			tracker.initialized = true;
		}

		for (auto it = animalDustTrackers_.begin(); it != animalDustTrackers_.end();) {
			if (activeAnimals.find(it->first) == activeAnimals.end()) {
				if (combatEffectWorld_.IsPlaying(it->second.handle)) {
					combatEffectWorld_.Stop(it->second.handle);
				}
				if (combatEffectWorld_.IsPlaying(it->second.alertHandle)) {
					combatEffectWorld_.Stop(it->second.alertHandle);
				}
				it = animalDustTrackers_.erase(it);
			} else {
				++it;
			}
		}
	}

	// ドロップ食材のキラキラ目印
	{
		std::unordered_set<const BaseDropFood*> activeFoods;
		for (const auto& food : DropFoodManager::GetInstance()->GetDropFoods()) {
			if (!food || food->IsPickUp()) {
				continue;
			}
			activeFoods.insert(food.get());
			auto& handle = dropFoodGlowHandles_[food.get()];
			if (dropFoodGlowEffect_.IsValid() && dropFoodGlowEffectScale_ > 0.01f) {
				const float s = dropFoodGlowEffectScale_;
				const Transform3D tf{
				    .scale = {s, s, s},
				    .translation = food->GetPosition(),
				};
				if (!combatEffectWorld_.IsPlaying(handle)) {
					handle = combatEffectWorld_.Play(dropFoodGlowEffect_, tf);
				} else {
					combatEffectWorld_.SetTransform(handle, tf);
				}
			} else if (combatEffectWorld_.IsPlaying(handle)) {
				combatEffectWorld_.Stop(handle);
			}
		}

		for (auto it = dropFoodGlowHandles_.begin(); it != dropFoodGlowHandles_.end();) {
			if (activeFoods.find(it->first) == activeFoods.end()) {
				if (combatEffectWorld_.IsPlaying(it->second)) {
					combatEffectWorld_.Stop(it->second);
				}
				it = dropFoodGlowHandles_.erase(it);
			} else {
				++it;
			}
		}
	}

	/* 戦闘エフェクト更新 */
	combatEffectWorld_.Update(static_cast<float>(System::DeltaTime()));

	/* コリジョンマネージャー更新 */
	CollisionManager::GetInstance()->Step();

	/* UI更新 */
	uiManager_->Update();
	uiManager_->UpdateCookingStatus(
		cookingController_->GetWok().GetBasePosition(),
		camera_.translation,
		cookingSystem.GetParameters(),
		player_->IsCookingMode() && cookingSystem.IsStoveActive());

#ifdef _DEBUG
	if (ImGui::Begin("GamePlay Debug")) {

		ImGui::Text("fps : %.2f", ImGui::GetIO().Framerate);
		ImGui::Separator();

		TextBoolColored("Num1 : Camera Follow", isCameraFollowEnabled_, "Enabled", "Disabled");
		TextBoolColored("Num2 : Mouse Camera", isMouseCameraEnabled_, "Enabled", "Disabled");
		TextBoolColored("Num3 : Cursor", isCursorVisible_, "Visible", "Hidden");
		if (ImGui::Checkbox("Cursor Visible", &isCursorVisible_)) {
			ApplyCursorVisibility(isCursorVisible_);
		}

		ImGui::Text("U : Open Feature Showcase");

		ImGui::Separator();

		// カメラ情報
		ImGui::DragFloat3("Camera Position", &camera_.translation.x, 0.05f);
		ImGui::DragFloat("Camera Yaw", &camera_.yaw, 0.01f, -6.28f, 6.28f);
		ImGui::DragFloat("Camera Pitch", &camera_.pitch, 0.01f, -1.57f, 1.57f);

		ImGui::Separator();
		ImGui::Text(
		    "Combat VFX: Hit[%s] Disappear[%s] Dust[%s] Hop[%s] Alert[%s] Glow[%s] Pickup[%s]", attackHitEffect_.IsValid() ? "OK" : "NG", enemyDisappearEffect_.IsValid() ? "OK" : "NG",
		    runDustEffect_.IsValid() ? "OK" : "NG", rabbitHopDustEffect_.IsValid() ? "OK" : "NG", enemyAlertEffect_.IsValid() ? "OK" : "NG", dropFoodGlowEffect_.IsValid() ? "OK" : "NG",
		    itemPickupEffect_.IsValid() ? "OK" : "NG");
		ImGui::SliderFloat("Attack Hit Scale", &attackHitEffectScale_, 0.1f, 3.0f, "%.2f");
		ImGui::SliderFloat("Enemy Disappear Scale", &enemyDisappearEffectScale_, 0.1f, 3.0f, "%.2f");
		ImGui::SliderFloat("Run Dust Scale", &runDustEffectScale_, 0.1f, 3.0f, "%.2f");
		ImGui::SliderFloat("Rabbit Hop Scale", &rabbitHopDustEffectScale_, 0.1f, 3.0f, "%.2f");
		ImGui::SliderFloat("Enemy Alert Scale", &enemyAlertEffectScale_, 0.1f, 3.0f, "%.2f");
		ImGui::SliderFloat("Boar Dust Back", &boarDustBackOffset_, 0.0f, 5.0f, "%.2f m");
		ImGui::SliderFloat("Deer Dust Back", &deerDustBackOffset_, 0.0f, 5.0f, "%.2f m");
		ImGui::SliderFloat("Drop Glow Scale", &dropFoodGlowEffectScale_, 0.1f, 3.0f, "%.2f");
		ImGui::SliderFloat("Item Pickup Scale", &itemPickupEffectScale_, 0.1f, 3.0f, "%.2f");
	}
	ImGui::End();

	player_->DrawImGuiDebug();
	cookingController_->DrawImGuiDebug();
	ingredientManager_->DrawImGuiDebug();
	stageManager_->DrawImGuiDebug();
	judgeManager_->DrawImGuiDebug();
	spawnAnimals_->BornAnimalsDebug();
	PlayerInventory::GetInstance()->Debug();

	CollisionManager::GetInstance()->DrawImGuiDebug();
	DrawScreenEffectDebugWindow();
#endif
}

void GamePlayScene::UpdateStoveInput() {
	if (!player_->IsCookingMode() || !IsStoveToggleTriggered()) {
		return;
	}

	auto& cookingSystem = cookingController_->GetCookingSystem();
	if (cookingSystem.IsStoveActive()) {
		cookingSystem.FinishCooking();
		cookingController_->ParkTools();
		if (cookingSystem.HasCompletedDish()) {
			ingredientManager_->ClearRice();
		}
		return;
	}

	ingredientManager_->ClearRice();
	cookingSystem.StartCooking();
}

bool GamePlayScene::IsStoveToggleTriggered() const {
	const auto rightJoyCon = JoyCon::Right();
	const auto xboxController = XboxController::Get();
	return Key::F.Trigger() ||
		(rightJoyCon.has_value() && rightJoyCon->Button(GamepadButtonCode::North).Trigger()) ||
		(xboxController.has_value() && xboxController->Button(GamepadButtonCode::North).Trigger());
}

void GamePlayScene::Draw() const {
	skybox_.SetScene();

	camera_.SetScene();
	light_.SetScene();
	toonLighting_.SetScene();
	
	// UI描画
	uiManager_->Draw();
	// プレイヤー描画
	player_->Draw();
	// 調理器具マネージャーの描画
	cookingController_->Draw();
	// 食材マネージャーの描画
	ingredientManager_->Draw();
	// ステージオブジェクト管理クラスの描画
	stageManager_->Draw();
	// 審査員マネージャーの描画
	judgeManager_->Draw();
	// 敵召喚マネージャーの描画
	spawnAnimals_->Draw();
	// ドロップ食材の描画
	DropFoodManager::GetInstance()->Draw();

#ifdef _DEBUG
	if (isAttackRayActiveThisFrame_) {
		DebugDraw::DrawLine(attackRayStart_, attackRayEnd_, attackRayColor_);
	}
#endif
}

void GamePlayScene::UpdateCamera() {
	float yawDelta = 0.0f;
	float pitchDelta = 0.0f;
	const float deltaTime = static_cast<float>(System::DeltaTime());

	auto processStickInput = [&](const Gamepad& gamepad) {
		Vector2 rightStick = gamepad.RightStick();

		// デッドゾーン処理
		if (std::abs(rightStick.x) < kDeadZone)
			rightStick.x = 0.0f;
		if (std::abs(rightStick.y) < kDeadZone)
			rightStick.y = 0.0f;

		yawDelta += rightStick.x * kStickSensitivity * deltaTime;
		pitchDelta -= rightStick.y * kStickSensitivity * deltaTime;
	};

	/* 右スティック＋ジャイロによる視点操作 */
	auto rightJoyCon = JoyCon::Right();
	if (rightJoyCon.has_value() && rightJoyCon->IsConnected()) {
		processStickInput(*rightJoyCon);

		if (rightJoyCon->HasGyroscope()) {
			const Vector3 rawGyro = rightJoyCon->Gyroscope(); // rad/s

			// 最初の60フレームで初期バイアスを取得
			constexpr int kInitFrames = 60;
			if (gyroInitSamples_ < kInitFrames) {
				gyroBias_.x += rawGyro.x;
				gyroBias_.y += rawGyro.y;
				gyroBias_.z += rawGyro.z;
				++gyroInitSamples_;
				if (gyroInitSamples_ == kInitFrames) {
					gyroBias_.x /= static_cast<float>(kInitFrames);
					gyroBias_.y /= static_cast<float>(kInitFrames);
					gyroBias_.z /= static_cast<float>(kInitFrames);
				}
			} else {
				const Vector3 correctedGyro{
				    rawGyro.x - gyroBias_.x,
				    rawGyro.y - gyroBias_.y,
				    rawGyro.z - gyroBias_.z,
				};

				// ほぼ完全静止時のみ、ごく緩やかにバイアスを追従
				const float speedSq = correctedGyro.x * correctedGyro.x + correctedGyro.y * correctedGyro.y + correctedGyro.z * correctedGyro.z;
				constexpr float kStillSpeedThreshold = 0.015f; // rad/s
				if (speedSq < kStillSpeedThreshold * kStillSpeedThreshold) {
					constexpr float kBiasAdaptRate = 0.005f;
					gyroBias_.x += correctedGyro.x * kBiasAdaptRate;
					gyroBias_.y += correctedGyro.y * kBiasAdaptRate;
					gyroBias_.z += correctedGyro.z * kBiasAdaptRate;
				}

				// しきい値を超えた分だけ滑らかに反映（遅延を抑えるため過度な平滑化は行わない）
				constexpr float kSoftDeadZone = 0.025f; // rad/s
				auto applySoftDeadZone = [&](float rate) -> float {
					const float absRate = std::abs(rate);
					if (absRate <= kSoftDeadZone) {
						return 0.0f;
					}
					const float sign = (rate >= 0.0f) ? 1.0f : -1.0f;
					return sign * (absRate - kSoftDeadZone);
				};

				const float activeYawRate = applySoftDeadZone(correctedGyro.y);
				const float activePitchRate = applySoftDeadZone(correctedGyro.x);

				const float stepYaw = activeYawRate * deltaTime * kGyroSensitivity * -1.0f;
				const float stepPitch = activePitchRate * deltaTime * kGyroSensitivity * -1.0f;

				yawDelta += stepYaw;
				pitchDelta += stepPitch;
			}
		}
	}

	const auto xboxController = XboxController::Get();
	if (xboxController.has_value()) {
		processStickInput(*xboxController);
	}

	/* マウスによる視点操作（デバッグ） */
	if (Key::Num2.Trigger()) { // Num2キーで入力有効状態切替
		isMouseCameraEnabled_ = !isMouseCameraEnabled_;
	}
	if (isMouseCameraEnabled_) {
		Vector2 mouseDelta = Mouse::Delta();
		yawDelta += mouseDelta.x * kMouseSensitivity * deltaTime;
		pitchDelta += mouseDelta.y * kMouseSensitivity * deltaTime;
	}

	/* Yボタンで上下方向のみ中央（pitch = 0.0f）へ戻す */
	if (!player_->IsCookingMode()) {
		const bool yTriggered = Key::Y.Trigger() || (rightJoyCon.has_value() && rightJoyCon->IsConnected() && rightJoyCon->Button(GamepadButtonCode::West).Trigger()) ||
		                        (xboxController.has_value() && xboxController->Button(GamepadButtonCode::West).Trigger());

		if (yTriggered) {
			isResettingPitchToCenter_ = true;
		}
	} else {
		isResettingPitchToCenter_ = false;
	}

	// 最終的なカメラ角度に反映
	camera_.yaw += yawDelta;

	if (isResettingPitchToCenter_) {
		constexpr float kTargetPitch = 0.0f;
		const float t = std::clamp(kPitchCenterResetSpeed * deltaTime, 0.0f, 1.0f);
		camera_.pitch += (kTargetPitch - camera_.pitch) * t;

		if (std::abs(kTargetPitch - camera_.pitch) <= 0.002f) {
			camera_.pitch = kTargetPitch;
			isResettingPitchToCenter_ = false;
		}
	} else {
		camera_.pitch += pitchDelta;
	}

	// Pitchの回転制限
	camera_.pitch = std::clamp(camera_.pitch, -kPitchLimit, kPitchLimit);
}

void GamePlayScene::ApplyCursorVisibility(bool visible) {
	if (visible) {
		while (ShowCursor(TRUE) < 0) {}
	} else {
		while (ShowCursor(FALSE) >= 0) {}
	}
}

#ifdef _DEBUG
void GamePlayScene::DrawScreenEffectDebugWindow() {
	ImGui::SetNextWindowSize(ImVec2(420.0f, 650.0f), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("GamePlay Screen Effects")) {
		if (!Graphics3D::IsValid(postProcessProfile_)) {
			ImGui::TextDisabled("Post process profile could not be loaded.");
			ImGui::End();
			return;
		}

		if (ImGui::Button("Reset Post Effects")) {
			screenEffectSettings_ = {};
			Graphics3D::ClearPostProcessOverrides(postProcessProfile_);
		}

		if (ImGui::CollapsingHeader("Scene", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::SliderFloat("Exposure EV", &screenEffectSettings_.exposureEV, -10.0f, 10.0f);
			ImGui::DragFloat3("Light Direction", &light_.direction.x, 0.01f, -1.0f, 1.0f);
			ImGui::ColorEdit3("Light Color", &light_.color.x);
			ImGui::SliderFloat("Light Intensity", &light_.intensity, 0.0f, 10.0f);
			ImGui::SliderFloat("Skybox Intensity", &skybox_.intensity, 0.0f, 10.0f);
			ImGui::SliderAngle("Skybox Rotation", &skybox_.rotation, -180.0f, 180.0f);
		}

		if (ImGui::CollapsingHeader("Toon Lighting", ImGuiTreeNodeFlags_DefaultOpen)) {
			if (ImGui::Button("Reset Toon Lighting")) {
				toonLighting_ = {};
			}
			ImGui::Checkbox("Enabled##ToonLighting", &toonLighting_.enabled);
			ImGui::ColorEdit3("Shadow Color##ToonLighting", &toonLighting_.shadowColor.x);
			ImGui::ColorEdit3("Middle Color##ToonLighting", &toonLighting_.middleColor.x);
			ImGui::ColorEdit3("Light Color##ToonLighting", &toonLighting_.lightColor.x);
			ImGui::SliderFloat("Shadow Threshold", &toonLighting_.shadowThreshold, 0.0f, 1.0f);
			ImGui::SliderFloat("Light Threshold", &toonLighting_.lightThreshold, toonLighting_.shadowThreshold, 1.0f);
			ImGui::SliderFloat("Smoothness##ToonLighting", &toonLighting_.smoothness, 0.0f, 0.5f);
		}

		if (ImGui::CollapsingHeader("Bloom", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::Checkbox("Enabled##Bloom", &screenEffectSettings_.bloom.enabled);
			ImGui::SliderFloat("Threshold##Bloom", &screenEffectSettings_.bloom.threshold, 0.0f, 10.0f);
			ImGui::SliderFloat("Soft Knee##Bloom", &screenEffectSettings_.bloom.softKnee, 0.0f, 1.0f);
			ImGui::SliderFloat("Intensity##Bloom", &screenEffectSettings_.bloom.intensity, 0.0f, 5.0f);
			ImGui::SliderFloat("Radius##Bloom", &screenEffectSettings_.bloom.radius, 0.0f, 1.0f);
		}

		if (ImGui::CollapsingHeader("Color Adjustment")) {
			ImGui::Checkbox("Enabled##ColorAdjustment", &screenEffectSettings_.colorAdjustment.enabled);
			ImGui::SliderFloat("Brightness", &screenEffectSettings_.colorAdjustment.brightness, -1.0f, 1.0f);
			ImGui::SliderFloat("Contrast", &screenEffectSettings_.colorAdjustment.contrast, 0.0f, 2.0f);
			ImGui::SliderFloat("Saturation", &screenEffectSettings_.colorAdjustment.saturation, 0.0f, 2.0f);
			ImGui::SliderFloat("Intensity##ColorAdjustment", &screenEffectSettings_.colorAdjustment.intensity, 0.0f, 1.0f);
			ImGui::ColorEdit4("Tint", &screenEffectSettings_.colorAdjustment.tint.x, ImGuiColorEditFlags_Float | ImGuiColorEditFlags_HDR);
		}

		if (ImGui::CollapsingHeader("Color Filters")) {
			ImGui::Checkbox("Grayscale", &screenEffectSettings_.grayscaleEnabled);
			ImGui::SliderFloat("Intensity##Grayscale", &screenEffectSettings_.grayscaleIntensity, 0.0f, 1.0f);
			ImGui::Checkbox("Sepia", &screenEffectSettings_.sepiaEnabled);
			ImGui::SliderFloat("Intensity##Sepia", &screenEffectSettings_.sepiaIntensity, 0.0f, 1.0f);
			ImGui::Checkbox("Color Inversion", &screenEffectSettings_.colorInversionEnabled);
			ImGui::SliderFloat("Intensity##ColorInversion", &screenEffectSettings_.colorInversionIntensity, 0.0f, 1.0f);
			ImGui::Checkbox("Posterization", &screenEffectSettings_.posterizationEnabled);
			ImGui::SliderFloat("Color Steps##Posterization", &screenEffectSettings_.posterizationColorSteps, 2.0f, 64.0f, "%.0f");
			ImGui::SliderFloat("Intensity##Posterization", &screenEffectSettings_.posterizationIntensity, 0.0f, 1.0f);
		}

		if (ImGui::CollapsingHeader("Lens Effects")) {
			ImGui::Checkbox("Lens Distortion", &screenEffectSettings_.lensDistortion.enabled);
			ImGui::SliderFloat("Distortion", &screenEffectSettings_.lensDistortion.distortion, -1.0f, 1.0f);
			ImGui::SliderFloat("Scale##LensDistortion", &screenEffectSettings_.lensDistortion.scale, 0.5f, 2.0f);
			ImGui::SliderFloat2("Center##LensDistortion", &screenEffectSettings_.lensDistortion.center.x, 0.0f, 1.0f);
			ImGui::Checkbox("Chromatic Aberration", &screenEffectSettings_.chromaticAberrationEnabled);
			ImGui::SliderFloat("Intensity##ChromaticAberration", &screenEffectSettings_.chromaticAberrationIntensity, 0.0f, 32.0f);
			ImGui::Checkbox("Vignette", &screenEffectSettings_.vignette.enabled);
			ImGui::SliderFloat("Intensity##Vignette", &screenEffectSettings_.vignette.intensity, 0.0f, 1.0f);
			ImGui::SliderFloat("Smoothness##Vignette", &screenEffectSettings_.vignette.smoothness, 0.001f, 1.0f);
			ImGui::SliderFloat("Roundness##Vignette", &screenEffectSettings_.vignette.roundness, 0.0f, 1.0f);
			ImGui::ColorEdit4("Color##Vignette", &screenEffectSettings_.vignette.color.x);
		}

		if (ImGui::CollapsingHeader("Blur / Sharpen")) {
			ImGui::Checkbox("Radial Blur", &screenEffectSettings_.radialBlur.enabled);
			ImGui::SliderFloat2("Center##RadialBlur", &screenEffectSettings_.radialBlur.center.x, 0.0f, 1.0f);
			ImGui::SliderFloat("Strength##RadialBlur", &screenEffectSettings_.radialBlur.strength, -0.25f, 0.25f);
			ImGui::SliderFloat("Sample Count##RadialBlur", &screenEffectSettings_.radialBlur.sampleCount, 2.0f, 32.0f, "%.0f");
			ImGui::Checkbox("Sharpen", &screenEffectSettings_.sharpen.enabled);
			ImGui::SliderFloat("Intensity##Sharpen", &screenEffectSettings_.sharpen.intensity, 0.0f, 2.0f);
			ImGui::SliderFloat("Threshold##Sharpen", &screenEffectSettings_.sharpen.threshold, 0.0f, 1.0f);
		}

		if (ImGui::CollapsingHeader("Pixel Effects / Anti-Aliasing")) {
			ImGui::Checkbox("FXAA", &screenEffectSettings_.fxaa.enabled);
			ImGui::SliderFloat("Edge Threshold##FXAA", &screenEffectSettings_.fxaa.edgeThreshold, 0.0312f, 0.333f);
			ImGui::SliderFloat("Minimum Edge Threshold##FXAA", &screenEffectSettings_.fxaa.minimumEdgeThreshold, 0.0f, 0.0833f);
			ImGui::SliderFloat("Blend Strength##FXAA", &screenEffectSettings_.fxaa.blendStrength, 0.0f, 1.0f);
			ImGui::Checkbox("Pixelation", &screenEffectSettings_.pixelationEnabled);
			ImGui::SliderFloat("Pixel Size", &screenEffectSettings_.pixelSize, 1.0f, 128.0f, "%.0f");
			ImGui::Checkbox("Ordered Dithering", &screenEffectSettings_.orderedDithering.enabled);
			ImGui::SliderFloat("Color Steps##OrderedDithering", &screenEffectSettings_.orderedDithering.colorSteps, 2.0f, 64.0f, "%.0f");
			ImGui::SliderFloat("Intensity##OrderedDithering", &screenEffectSettings_.orderedDithering.intensity, 0.0f, 1.0f);
			ImGui::SliderFloat("Scale##OrderedDithering", &screenEffectSettings_.orderedDithering.scale, 1.0f, 8.0f);
		}
	}
	ImGui::End();

	ApplyScreenEffectSettings();
}

void GamePlayScene::ApplyScreenEffectSettings() {
	if (!Graphics3D::IsValid(postProcessProfile_)) {
		return;
	}

	const auto setEnabled = [this](const char* effectId, bool enabled) {
		Graphics3D::SetPostProcessEffectEnabled(postProcessProfile_, effectId, enabled);
	};
	const auto setFloat = [this](const char* effectId, const char* parameterName, float value) {
		Graphics3D::SetPostProcessParameter(postProcessProfile_, effectId, parameterName, value);
	};

	Graphics3D::SetToneMappingParameter(postProcessProfile_, "ExposureEV", screenEffectSettings_.exposureEV);

	setEnabled("MainBloom", screenEffectSettings_.bloom.enabled);
	setFloat("MainBloom", "Threshold", screenEffectSettings_.bloom.threshold);
	setFloat("MainBloom", "SoftKnee", screenEffectSettings_.bloom.softKnee);
	setFloat("MainBloom", "Intensity", screenEffectSettings_.bloom.intensity);
	setFloat("MainBloom", "Radius", screenEffectSettings_.bloom.radius);

	setEnabled("SceneColor", screenEffectSettings_.colorAdjustment.enabled);
	setFloat("SceneColor", "Brightness", screenEffectSettings_.colorAdjustment.brightness);
	setFloat("SceneColor", "Contrast", screenEffectSettings_.colorAdjustment.contrast);
	setFloat("SceneColor", "Saturation", screenEffectSettings_.colorAdjustment.saturation);
	setFloat("SceneColor", "Intensity", screenEffectSettings_.colorAdjustment.intensity);
	Graphics3D::SetPostProcessParameter(postProcessProfile_, "SceneColor", "Tint", screenEffectSettings_.colorAdjustment.tint);

	setEnabled("Grayscale", screenEffectSettings_.grayscaleEnabled);
	setFloat("Grayscale", "Intensity", screenEffectSettings_.grayscaleIntensity);
	setEnabled("Posterization", screenEffectSettings_.posterizationEnabled);
	setFloat("Posterization", "ColorSteps", screenEffectSettings_.posterizationColorSteps);
	setFloat("Posterization", "Intensity", screenEffectSettings_.posterizationIntensity);
	setEnabled("Sepia", screenEffectSettings_.sepiaEnabled);
	setFloat("Sepia", "Intensity", screenEffectSettings_.sepiaIntensity);
	setEnabled("ColorInversion", screenEffectSettings_.colorInversionEnabled);
	setFloat("ColorInversion", "Intensity", screenEffectSettings_.colorInversionIntensity);

	setEnabled("LensDistortion", screenEffectSettings_.lensDistortion.enabled);
	setFloat("LensDistortion", "Distortion", screenEffectSettings_.lensDistortion.distortion);
	setFloat("LensDistortion", "Scale", screenEffectSettings_.lensDistortion.scale);
	Graphics3D::SetPostProcessParameter(postProcessProfile_, "LensDistortion", "Center", screenEffectSettings_.lensDistortion.center);
	setEnabled("RadialBlur", screenEffectSettings_.radialBlur.enabled);
	Graphics3D::SetPostProcessParameter(postProcessProfile_, "RadialBlur", "Center", screenEffectSettings_.radialBlur.center);
	setFloat("RadialBlur", "Strength", screenEffectSettings_.radialBlur.strength);
	setFloat("RadialBlur", "SampleCount", screenEffectSettings_.radialBlur.sampleCount);
	setEnabled("ChromaticAberration", screenEffectSettings_.chromaticAberrationEnabled);
	setFloat("ChromaticAberration", "Intensity", screenEffectSettings_.chromaticAberrationIntensity);

	setEnabled("Vignette", screenEffectSettings_.vignette.enabled);
	setFloat("Vignette", "Intensity", screenEffectSettings_.vignette.intensity);
	setFloat("Vignette", "Smoothness", screenEffectSettings_.vignette.smoothness);
	setFloat("Vignette", "Roundness", screenEffectSettings_.vignette.roundness);
	Graphics3D::SetPostProcessParameter(postProcessProfile_, "Vignette", "Color", screenEffectSettings_.vignette.color);
	setEnabled("Sharpen", screenEffectSettings_.sharpen.enabled);
	setFloat("Sharpen", "Intensity", screenEffectSettings_.sharpen.intensity);
	setFloat("Sharpen", "Threshold", screenEffectSettings_.sharpen.threshold);

	setEnabled("FXAA", screenEffectSettings_.fxaa.enabled);
	setFloat("FXAA", "EdgeThreshold", screenEffectSettings_.fxaa.edgeThreshold);
	setFloat("FXAA", "MinimumEdgeThreshold", screenEffectSettings_.fxaa.minimumEdgeThreshold);
	setFloat("FXAA", "BlendStrength", screenEffectSettings_.fxaa.blendStrength);
	setEnabled("Pixelation", screenEffectSettings_.pixelationEnabled);
	setFloat("Pixelation", "PixelSize", screenEffectSettings_.pixelSize);
	setEnabled("OrderedDithering", screenEffectSettings_.orderedDithering.enabled);
	setFloat("OrderedDithering", "ColorSteps", screenEffectSettings_.orderedDithering.colorSteps);
	setFloat("OrderedDithering", "Intensity", screenEffectSettings_.orderedDithering.intensity);
	setFloat("OrderedDithering", "Scale", screenEffectSettings_.orderedDithering.scale);
}
#endif
