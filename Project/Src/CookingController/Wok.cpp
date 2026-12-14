#include "Wok.h"

#include "LGF/Parameter.h"

#include "imgui.h"

#include "Input/XboxController.h"

#include <stdexcept>

#include "AppMath/AppMath.h"

using namespace LGF;

namespace {

	constexpr const char* kWokParameterFilePath = "../Assets/Parameters/Wok.json";
	constexpr float kLiftHeight = 0.32f; // 鍋振りで持ち上げる高さ
	constexpr float kTiltAngle = 0.25f; // 鍋振りの最大傾き（ラジアン）
	constexpr float kXboxTriggerThreshold = 0.5f;

	struct WokParameters {
		Vector3 outerApexOffset;
		float outerRadius;
		float innerRadius;
		float height;
		float restitution;
		float friction;
		float transferDuration;
	};

	template <class T>
	T ReadParameter(const ParameterDocument& document, const char* path) {
		const auto value = document.Get<T>(path);
		if (!value) {
			throw std::runtime_error(std::string("Invalid wok parameter: ") + path);
		}
		return *value;
	}

	WokParameters LoadWokParameters() {
		ParameterDocument document;
		const ParameterIoResult result = document.Load(kWokParameterFilePath);
		if (!result) {
			throw std::runtime_error(result.message);
		}

		return WokParameters{
			.outerApexOffset = ReadParameter<Vector3>(document, "Shape/OuterApexOffset"),
			.outerRadius = ReadParameter<float>(document, "Shape/OuterRadius"),
			.innerRadius = ReadParameter<float>(document, "Shape/InnerRadius"),
			.height = ReadParameter<float>(document, "Shape/Height"),
			.restitution = ReadParameter<float>(document, "Material/Restitution"),
			.friction = ReadParameter<float>(document, "Material/Friction"),
			.transferDuration = std::max(0.001f, document.GetOr<float>("Transfer/Duration", 0.3f)),
		};
	}

	const WokParameters& GetWokParameters() {
		static const WokParameters parameters = LoadWokParameters();
		return parameters;
	}

}

Wok::Wok(Physics::PhysicsWorld& physicsWorld, Physics::PhysicsParticleRenderGroupHandle riceRenderGroup) :
	physicsWorld_(&physicsWorld),
	riceRenderGroup_(riceRenderGroup) {
	basePosition_ = kBasePosition;
	baseRotation_ = kBaseRotation;
	position_ = basePosition_;
	rotation_ = baseRotation_;

	calibration_ = std::make_unique<Calibration>();

	const WokParameters& parameters = GetWokParameters();
	transferDuration_ = parameters.transferDuration;
	physicsHandle_ = physicsWorld_->AddKinematicObject(
		Collision::SphericalShellCap{},
		Physics::KinematicObjectOptions{
			.material = {
				.restitution = parameters.restitution,
				.friction = parameters.friction,
			},
			.objectHandle = { 10u, 1u },
		});
	UpdatePhysicsShape();
}

Wok::~Wok() {
	if (physicsWorld_ != nullptr) {
		physicsWorld_->RemoveKinematicObject(physicsHandle_);
	}
}

void Wok::Update() {
	const float dt = static_cast<float>(System::DeltaTime());
	if (transferTimeRemaining_ > 0.0f) {
		UpdateTransfer(dt);
		return;
	}

	const auto xboxController = XboxController::Get();
	const bool isXboxShakeTriggered = xboxController.has_value() &&
		xboxController->LeftTrigger() >= kXboxTriggerThreshold;
	const bool isJoyConShakeTriggered = calibration_->GetShakeStrength(
		JoyConType::Left,
		DeadZoneType::Large);

	// アニメーション未稼働＆上下判定取得したら
	if (canShake_ && !isAnimationPlaying_ &&
		(isJoyConShakeTriggered || isXboxShakeTriggered)) {
		isAnimationPlaying_ = true;
		animationTime_ = 0.0f;
	}

	// 鍋振り許可が降りていなければアニメーションを強制ストップ
	if (!canShake_) {
		isAnimationPlaying_ = false;
		animationTime_ = 0.0f;
	}

	// アニメーション稼働中なら
	if (isAnimationPlaying_) {
		const float pi = 3.14159265f;

		// アニメーション時間を加算
		animationTime_ += dt;

		// 進行度を0.0～1.0に制限
		float progress = animationTime_ / animationDuration_;
		progress = std::min(progress, 1.0f);

		// 初期位置・初期回転
		position_ = basePosition_;
		rotation_ = baseRotation_;

		// 0 → 1 → 0 の上下移動
		position_.y = kBasePosition.y + kLiftHeight * std::sin(
			progress * pi
		);

		// 回転を変化させる
		const float angle = kTiltAngle * std::sin(
			progress * 2.0f * pi
		);
		rotation_.x = baseRotation_.x + angle;

		// アニメーション終了
		if (animationTime_ >= animationDuration_) {
			isAnimationPlaying_ = false;
			position_ = basePosition_;
			rotation_ = baseRotation_;
		}
	} else {
		// 通常時は線形補間で追従
		constexpr float kFollowLerpRate = 0.25f;
		position_ = AppMath::Lerp(position_, basePosition_, kFollowLerpRate);
		rotation_ = AppMath::Lerp(rotation_, baseRotation_, kFollowLerpRate);
	}

	UpdatePhysicsShape();

	/* 左Joy-Conのジャイロ操作 */
	const float returnT = std::clamp(kGyroTiltReturnRate * dt, 0.0f, 1.0f);
	gyroTiltOffset_.x += (0.0f - gyroTiltOffset_.x) * returnT;
	gyroTiltOffset_.y = 0.0f;
	gyroTiltOffset_.z += (0.0f - gyroTiltOffset_.z) * returnT;

	// プレイヤー移動中のみ左Joy-Conジャイロで前後左右に傾ける
	if (canGyroTilt_ && !isAnimationPlaying_) {
		const auto leftJoyCon = JoyCon::Left();
		if (leftJoyCon.has_value() && leftJoyCon->IsConnected() && leftJoyCon->HasGyroscope()) {
			const Vector3 gyroRate = leftJoyCon->Gyroscope();     // rad/s
			const Vector3 rotDelta = leftJoyCon->RotationDelta(); // rad

			// 軸の割り当て（x:前後傾き, z:左右傾き）は実機の持ち方・座標系に合わせて調整
			if (std::abs(gyroRate.x) > kGyroTiltDeadZoneRadPerSec) {
				gyroTiltOffset_.x += rotDelta.x * kGyroTiltSensitivity;
			}
			if (std::abs(gyroRate.y) > kGyroTiltDeadZoneRadPerSec) {
				gyroTiltOffset_.z += rotDelta.y * kGyroTiltSensitivity;
			}

			gyroTiltOffset_.x = std::clamp(gyroTiltOffset_.x, -kGyroTiltMaxAngle, kGyroTiltMaxAngle);
			gyroTiltOffset_.z = std::clamp(gyroTiltOffset_.z, -kGyroTiltMaxAngle, kGyroTiltMaxAngle);
		}
	} else {
		// 通常時は線形補間で追従＋左Joy-Conジャイロの傾き
		constexpr float kFollowLerpRate = 0.25f;
		const Vector3 targetRotation{
			baseRotation_.x + gyroTiltOffset_.x,
			baseRotation_.y,
			baseRotation_.z + gyroTiltOffset_.z,
		};
		position_ = AppMath::Lerp(position_, basePosition_, kFollowLerpRate);
		rotation_ = AppMath::Lerp(rotation_, targetRotation, kFollowLerpRate);
	}
}

void Wok::BeginTransfer(bool snapPosition) {
	transferStartPosition_ = position_;
	transferStartRotation_ = rotation_;
	transferTimeRemaining_ = transferDuration_;
	snapTransferPosition_ = snapPosition;
	isAnimationPlaying_ = false;
	animationTime_ = 0.0f;
}

void Wok::UpdateTransfer(float dt) {
	const float remainingTime = std::max(transferTimeRemaining_ - dt, 0.0f);
	const float progress = 1.0f - remainingTime / transferDuration_;
	const float blend = progress * progress * (3.0f - 2.0f * progress);
	const Vector3 nextPosition = snapTransferPosition_ ? basePosition_ : AppMath::Lerp(transferStartPosition_, basePosition_, blend);
	const Vector3 offset = nextPosition - position_;

	// 回転を反映する前に、現在の鍋の内側にいる米を鍋と一緒に移動する
	if (nextPosition != position_ &&
		!physicsWorld_->TranslateKinematicSphericalShellCap(physicsHandle_, riceRenderGroup_, offset)) {
		return;
	}

	transferTimeRemaining_ = remainingTime;
	position_ = nextPosition;
	rotation_ = AppMath::Lerp(transferStartRotation_, baseRotation_, blend);
	UpdatePhysicsShape();
}

void Wok::Draw() const {
	// モデル描画
	if (model_.IsValid()) {
		Matrix4x4 worldMatrix = Math::MakeAffineMatrix(
			{ 1.0f, 1.0f, 1.0f },
			Math::MakeQuaternion(rotation_),
			position_
		);

		ModelDrawOptions options{};
		options.color = Color::White;

		model_.Draw(worldMatrix, options);
	}
}

void Wok::DrawImGuiDebug() {
#ifdef _DEBUG
	ImGui::Begin("Wok");

	if (ImGui::Button("Trigger Shake Animation")) {
		TriggerShakeAnimation();
	}
	ImGui::Text("Animation: [%s]", isAnimationPlaying_ ? "PLAYING" : "Idle");
	ImGui::ProgressBar(GetAnimationProgress(), ImVec2(-1, 0), "Progress");

	ImGui::DragFloat3("Position", &position_.x, 0.01f);
	ImGui::DragFloat3("Rotation", &rotation_.x, 0.01f);

	ImGui::End();
#endif	
}

Vector3 Wok::GetRiceSpawnPosition() const {
	const Matrix4x4 rotationMatrix = Math::MakeRotateMatrix(
		Math::MakeQuaternion(rotation_));
	return position_ + Math::TransformNormal(
		{ 0.0f, 0.65f, 0.0f },
		rotationMatrix);
}

void Wok::SetBaseTransform(const LGF::Vector3& basePos, const LGF::Vector3& baseRot) {
	basePosition_ = basePos;
	baseRotation_ = baseRot;
}

void Wok::UpdatePhysicsShape() {
	if (physicsWorld_ == nullptr) {
		return;
	}

	const WokParameters& parameters = GetWokParameters();
	const Matrix4x4 rotationMatrix = Math::MakeRotateMatrix(
		Math::MakeQuaternion(rotation_));
	const Vector3 outerApex = position_ + Math::TransformNormal(
		parameters.outerApexOffset,
		rotationMatrix);
	const Vector3 axis = Math::TransformNormal(
		{ 0.0f, 1.0f, 0.0f },
		rotationMatrix);

	physicsWorld_->SetKinematicObjectShape(
		physicsHandle_,
		Collision::SphericalShellCap{
			.outerApex = outerApex,
			.axis = axis,
			.outerRadius = parameters.outerRadius,
			.innerRadius = parameters.innerRadius,
			.height = parameters.height,
		});
}
