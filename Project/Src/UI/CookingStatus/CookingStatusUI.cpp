#include "CookingStatusUI.h"

#include "CookingController/CookingParameters.h"
#include "LGF/LGFMath.h"

#include <algorithm>
#include <cmath>

#ifdef _DEBUG
#include <imgui.h>
#endif

using namespace LGF;

namespace {

	// 鍋を基準としたパネル位置と、調整済みの初期値
	constexpr Vector3 kPanelOffset = {-1.39f, 1.00f, -0.65f};
	constexpr Vector3 kPanelTranslation = {0.4f, 0.04f, -0.48f};
	constexpr Vector3 kPanelAngles = {40.0f * Math::DEG_TO_RAD, -16.0f * Math::DEG_TO_RAD, 0.0f};
	constexpr float kPanelScale = 0.7f;
	constexpr float kPanelCameraDistance = 2.40f;
	constexpr Vector2 kPanelSize = {1.30f, 0.68f};
	constexpr float kGaugeStartX = -0.19f;
	constexpr float kGaugeWidth = 0.58f;
	constexpr float kGaugeHeight = 0.075f;
	constexpr float kGaugeFillHeight = 0.055f;
	constexpr int kGaugeMaxValue = 100;
	constexpr float kFillDepth = -0.028f;
	constexpr Vector4 kTextColor = {0.92f, 0.95f, 1.0f, 1.0f};

}

void CookingStatusUI::Initialize() {
	ResetPanelPlacement();
	font_ = Font3D("../Assets/Fonts/OnionGeki/OnionGeki.ttf", 32u);
	canvas_ = uiWorld_.AddCanvas({
		.space = UICanvasSpace::World,
		.orientation = UIWorldOrientation::Fixed,
		.isVisible = false,
	});

	// パネル面から手前へずらして枠と背景を重ねる
	AddPanel({}, kPanelSize, {0.22f, 0.33f, 0.46f, 1.0f});
	AddPanel({0.0f, 0.0f, -0.008f}, {1.278f, 0.658f}, {0.045f, 0.075f, 0.13f, 1.0f});

	InitializeGauge(gauges_[0], 0.21f, "パラパラ度", {0.33f, 0.84f, 0.91f, 1.0f});
	InitializeGauge(gauges_[1], 0.07f, "旨味", {1.0f, 0.72f, 0.31f, 1.0f});
	InitializeGauge(gauges_[2], -0.07f, "ボリューム", {0.52f, 0.84f, 0.52f, 1.0f});
	InitializeGauge(gauges_[3], -0.21f, "焦げ度", {1.0f, 0.48f, 0.48f, 1.0f});
}

void CookingStatusUI::Update(const Vector3& wokBasePosition, const Vector3& cameraPosition, const CookingParameters& parameters, bool isVisible) {
	isVisible_ = isVisible;
	uiWorld_.SetVisible(canvas_, isVisible_);
	if (isVisible_) {
		UpdatePanelTransform(wokBasePosition, cameraPosition);
		UpdateGauge(gauges_[0], parameters.fluffiness);
		UpdateGauge(gauges_[1], parameters.umami);
		UpdateGauge(gauges_[2], parameters.volume);
		UpdateGauge(gauges_[3], parameters.burnt);
	}
	uiWorld_.Update({.isCursorEnabled = false});
}

void CookingStatusUI::Draw() const {
	if (!isVisible_) {
		return;
	}

	uiWorld_.Draw();
	DrawLabels();
}

void CookingStatusUI::ResetPanelPlacement() {
	panelTranslation_ = kPanelTranslation;
	panelAngles_ = kPanelAngles;
	panelScale_ = kPanelScale;
#ifdef _DEBUG
	cameraDistanceOffset_ = 0.0f;
#endif
}

void CookingStatusUI::UpdatePanelTransform(const Vector3& wokBasePosition, const Vector3& cameraPosition) {
	const Vector3 cameraToBasePanel = wokBasePosition + kPanelOffset - cameraPosition;
	const float defaultDistanceOffset = kPanelCameraDistance - Math::Length(cameraToBasePanel + kPanelTranslation);
	float distanceOffset = defaultDistanceOffset;
#ifdef _DEBUG
	DrawImGuiDebug(cameraToBasePanel, defaultDistanceOffset);
	distanceOffset += cameraDistanceOffset_;
#endif

	// カメラからパネルへ伸びる方向に沿って距離だけを変える
	const Vector3 cameraToPanel = cameraToBasePanel + panelTranslation_;
	const float currentDistance = Math::Length(cameraToPanel);
	Vector3 panelPosition = cameraPosition + cameraToPanel;
	if (currentDistance > Math::EPSILON) {
		const float distance = std::max(0.2f, currentDistance + distanceOffset);
		panelPosition = cameraPosition + cameraToPanel * (distance / currentDistance);
	}

	panelTransform_ = {
		.position = panelPosition,
		.rotation = Math::MakeQuaternion(panelAngles_),
		.scale = {panelScale_, panelScale_, panelScale_},
	};
	uiWorld_.SetTransform3D(canvas_, panelTransform_);
}

void CookingStatusUI::DrawLabels() const {
	const Matrix4x4 panelMatrix = Math::MakeAffineMatrix(panelTransform_.scale, panelTransform_.rotation, panelTransform_.position);
	for (const auto& label : labels_) {
		const Vector3 labelPosition = Math::Transform(label.position, panelMatrix);
		font_.Draw(
			label.text,
			labelPosition,
			{
				.color = label.color,
				.anchor = {0.5f, 0.5f},
				.worldUnitsPerPixel = label.worldUnitsPerPixel * panelScale_,
				.mode = Font3DMode::World,
				.rotation = panelTransform_.rotation,
			});
	}
}

#ifdef _DEBUG
void CookingStatusUI::DrawImGuiDebug(const Vector3& cameraToBasePanel, float defaultDistanceOffset) {
	if (ImGui::Begin("Cooking Panel Debug")) {
		ImGui::DragFloat3("Translate (X / Y / Z)", &panelTranslation_.x, 0.02f);
		ImGui::DragFloat("Scale", &panelScale_, 0.01f, 0.10f, 2.00f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
		const float defaultDistance = Math::Length(cameraToBasePanel + panelTranslation_) + defaultDistanceOffset;
		float distance = std::max(0.2f, defaultDistance + cameraDistanceOffset_);
		if (ImGui::DragFloat("Camera Distance", &distance, 0.05f, 0.20f, 15.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
			cameraDistanceOffset_ = distance - defaultDistance;
		}
		ImGui::SliderAngle("Pitch", &panelAngles_.x, -90.0f, 90.0f);
		ImGui::SliderAngle("Yaw", &panelAngles_.y, -180.0f, 180.0f);
		ImGui::SliderAngle("Roll", &panelAngles_.z, -90.0f, 90.0f);
		if (ImGui::Button("Reset")) {
			ResetPanelPlacement();
		}
	}
	ImGui::End();
}
#endif

void CookingStatusUI::InitializeGauge(Gauge& gauge, float y, const char* name, const Vector4& color) {
	gauge.y = y;
	const float centerX = kGaugeStartX + kGaugeWidth * 0.5f;
	AddPanel({centerX, y, -0.018f}, {kGaugeWidth, kGaugeHeight}, {0.12f, 0.18f, 0.28f, 1.0f});
	gauge.fill = AddPanel({centerX, y, kFillDepth}, {kGaugeWidth, kGaugeFillHeight}, color);
	uiWorld_.SetVisible(gauge.fill, false);
	gauge.valueLabelIndex = AddLabel({0.51f, y, 0.0f}, "0", kTextColor, 0.0028f);
	AddLabel({-0.41f, y, 0.0f}, name, color, 0.0021f);
}

void CookingStatusUI::UpdateGauge(Gauge& gauge, float value) {
	const int clampedValue = std::clamp(static_cast<int>(std::round(value)), 0, kGaugeMaxValue);
	if (gauge.value == clampedValue) {
		return;
	}

	gauge.value = clampedValue;
	labels_[gauge.valueLabelIndex].text = std::to_string(clampedValue);
	uiWorld_.SetVisible(gauge.fill, clampedValue > 0);
	if (clampedValue > 0) {
		// ゲージの左端を固定し、評価値に応じて右へ伸ばす
		const float width = kGaugeWidth * static_cast<float>(clampedValue) / kGaugeMaxValue;
		uiWorld_.SetTransform3D(gauge.fill, {
			.position = {kGaugeStartX + width * 0.5f, gauge.y, kFillDepth},
			.size = {width, kGaugeFillHeight},
		});
	}
}

UIHandle CookingStatusUI::AddPanel(const Vector3& position, const Vector2& size, const Vector4& color) {
	return uiWorld_.AddPanel({
		.element = {.parent = canvas_},
		.transform3D = {.position = position, .size = size},
		.color = color,
	});
}

std::size_t CookingStatusUI::AddLabel(const Vector3& position, const std::string& text, const Vector4& color, float worldUnitsPerPixel) {
	labels_.push_back({
		.position = {position.x, position.y, position.z - 0.036f},
		.text = text,
		.color = color,
		.worldUnitsPerPixel = worldUnitsPerPixel,
	});
	return labels_.size() - 1;
}
