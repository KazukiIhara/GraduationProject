#include "CookingController.h"

#include <cmath>
#include "LGF/System.h"

#include "imgui.h"

CookingController::CookingController(LGF::Physics::PhysicsWorld& physicsWorld, LGF::Physics::PhysicsParticleRenderGroupHandle riceRenderGroup) {
	wok_ = std::make_unique<Wok>(physicsWorld, riceRenderGroup);
	ladle_ = std::make_unique<Ladle>(physicsWorld);
	cookingSystem_ = std::make_unique<CookingSystem>();
	cookingSystem_->BindWok(wok_.get());
}

void CookingController::Update(bool isCookingMode, bool justEnteredCookingMode, const LGF::Vector3& leftHandPos, const LGF::Vector3& rightHandPos, const LGF::Vector3& playerRot, bool useCameraFollow, const LGF::Vector3& cameraPos, float cameraYaw, float cameraPitch) {
	
	// 点火中のみ鍋振りと炒め操作を許可
	const bool canCook = isCookingMode && cookingSystem_->IsStoveActive();
	wok_->SetCanShake(canCook);
	// 移動モード中のみ攻撃許可（料理中は不可）
	ladle_->SetCanAttack(!isCookingMode);

	// 調理に入ると鍋と米をコンロ前へ移し、戦闘へ戻ると一緒に手元へ寄せる
	const bool enteredCookingMode = isCookingMode && (justEnteredCookingMode || !wasCookingMode_);
	const bool leftCookingMode = !isCookingMode && wasCookingMode_;
	wasCookingMode_ = isCookingMode;
	if (enteredCookingMode) {
		wok_->SetBaseTransform({0.0f, 2.5f, 0.0f}, {0.0f, 0.0f, 0.0f});
		wok_->BeginTransfer(true);
		ladle_->SetBaseTransform({0.15f, 3.0f, -0.15f}, {-1.35f, 0.0f, -0.25f}, true);
	// 調理中でなければ両手位置に追従
	} else if (!isCookingMode) {
		if (useCameraFollow) {
			// カメラのPitch・Yawからカメラ回転行列を作成
			const LGF::Matrix4x4 pitchMat = LGF::Math::MakeRotateXMatrix(cameraPitch);
			const LGF::Matrix4x4 yawMat = LGF::Math::MakeRotateYMatrix(cameraYaw);
			const LGF::Matrix4x4 cameraRotMat = pitchMat * yawMat;

			// ローカルオフセットをカメラの向きで回転し、位置関係を維持したままワールド座標へ
			const LGF::Vector3 wokTargetPos = cameraPos + LGF::Math::TransformNormal(kCameraWokLocalOffset, cameraRotMat);
			const LGF::Vector3 ladleTargetPos = cameraPos + LGF::Math::TransformNormal(kCameraLadleLocalOffset, cameraRotMat);

			// カメラの向きを手持ち角度に反映
			const LGF::Vector3 wokTargetRot = {
				kWokHandBaseRot.x + cameraPitch,
				kWokHandBaseRot.y + cameraYaw,
				kWokHandBaseRot.z
			};
			const LGF::Vector3 ladleTargetRot = {
				kLadleHandBaseRot.x + cameraPitch,
				kLadleHandBaseRot.y + cameraYaw,
				kLadleHandBaseRot.z
			};

			wok_->SetBaseTransform(wokTargetPos, wokTargetRot);
			ladle_->SetBaseTransform(ladleTargetPos, ladleTargetRot, false);
		} else {
			// 従来のプレイヤー手元基準追従
			wok_->SetBaseTransform(leftHandPos, {0.0f, playerRot.y, 0.0f});
			ladle_->SetBaseTransform(rightHandPos, {-1.35f, playerRot.y, -0.25f}, false);
		}
	}

	if (leftCookingMode) {
		wok_->BeginTransfer(false);
	}

	// 各調理器具の更新
	wok_->Update();
	ladle_->Update(isCookingMode, canCook, *wok_);

	const float dt = static_cast<float>(LGF::System::DeltaTime());

	// 鍋振りのトリガー検知
	const bool currentShaking = wok_->IsAnimationPlaying();
	if (!prevWokShaking_ && currentShaking) {
		WokShakeDirection direction = WokShakeDirection::Vertical;
		ShakeStrengthLevel strength = ShakeStrengthLevel::Medium;
		cookingSystem_->OnWokShake(direction, strength);
	}
	prevWokShaking_ = currentShaking;

	// おたまのスイング量から炒め強度を反映
	const float currentOffsetZ = ladle_->GetCurrentSwingOffsetZ();
	const float deltaOffsetZ = currentOffsetZ - prevLadleOffsetZ_;
	cookingSystem_->ProcessLadleSwing(deltaOffsetZ, dt);
	prevLadleOffsetZ_ = currentOffsetZ;

	// 調理システム更新（パラメータ・SE・調理VFX更新）
	cookingSystem_->Update(
		dt,
		isCookingMode,
		currentShaking,
		std::abs(ladle_->GetSwingNormalized())
	);
}

void CookingController::Draw() const {
	// 各調理器具の描画
	wok_->Draw();
	ladle_->Draw();
}

void CookingController::DrawImGuiDebug() {
	// 各調理器具および調理システムのデバッグ描画
	cookingSystem_->DrawImGuiDebug();
	wok_->DrawImGuiDebug();
	ladle_->DrawImGuiDebug();
}
