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
	const bool hasCompletedDish = cookingSystem_->HasCompletedDish();
	wok_->SetCanShake(canCook);

	const bool enteredCookingMode = isCookingMode && (justEnteredCookingMode || !wasCookingMode_);
	const bool leftCookingMode = !isCookingMode && wasCookingMode_;
	wasCookingMode_ = isCookingMode;
	if (!hasCompletedDish && (enteredCookingMode || (canCook && areToolsParked_))) {
		areToolsParked_ = false;
		wok_->SetBaseTransform(kWokCookingPosition, {0.0f, 0.0f, 0.0f});
		wok_->BeginTransfer(true);
		ladle_->SetBaseTransform(kLadleCookingPosition, kLadleCookingRotation, true);
	}

	// 調理場に置いてある間は、移動しても調理器具は手元に戻さない
	if (!isCookingMode && !areToolsParked_) {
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

	if (leftCookingMode && !areToolsParked_) {
		wok_->BeginTransfer(false);
	}

	if (hasCompletedDish) {
		completedDishPosition_ = rightHandPos;
		completedDishRotation_ = {0.0f, playerRot.y, 0.0f};
		if (useCameraFollow) {
			const LGF::Matrix4x4 pitchMat = LGF::Math::MakeRotateXMatrix(cameraPitch);
			const LGF::Matrix4x4 yawMat = LGF::Math::MakeRotateYMatrix(cameraYaw);
			completedDishPosition_ = cameraPos + LGF::Math::TransformNormal(kCameraDishLocalOffset, pitchMat * yawMat);
			completedDishRotation_.y = cameraYaw;
		}
	}

	// 各調理器具の更新
	ladle_->SetCanAttack(!isCookingMode && !areToolsParked_);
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

void CookingController::ParkTools() {
	areToolsParked_ = true;
	wok_->SetBaseTransform(kWokCookingPosition, {0.0f, 0.0f, 0.0f});
	ladle_->SetBaseTransform(kLadleRestPosition, kLadleRestRotation, true);
}

void CookingController::Draw() const {
	// 各調理器具の描画
	wok_->Draw();
	ladle_->Draw();

	if (cookingSystem_->HasCompletedDish() && completedDishModel_.IsValid()) {
		const LGF::Matrix4x4 worldMatrix = LGF::Math::MakeAffineMatrix(
			kDishScale,
			LGF::Math::MakeQuaternion(completedDishRotation_),
			completedDishPosition_);
		completedDishModel_.Draw(worldMatrix, LGF::ModelDrawOptions{});
	}
}

void CookingController::DrawImGuiDebug() {
	// 各調理器具および調理システムのデバッグ描画
	cookingSystem_->DrawImGuiDebug();
	wok_->DrawImGuiDebug();
	ladle_->DrawImGuiDebug();
}
