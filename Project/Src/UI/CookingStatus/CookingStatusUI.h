#pragma once

#include "LGF/UI/UIWorld.h"

#include <array>
#include <string>
#include <vector>

struct CookingParameters;

/// <summary>
/// 調理中の評価値を鍋の横に表示する3Dパネル
/// </summary>
class CookingStatusUI
{
public:
	void Initialize();
	void Update(const LGF::Vector3& wokBasePosition, const LGF::Vector3& cameraPosition, const CookingParameters& parameters, bool isVisible);
	void Draw() const;

private:
	struct Gauge {
		LGF::UIHandle fill;
		std::size_t valueLabelIndex = 0;
		float y = 0.0f;
		int value = 0;
	};

	struct Label {
		LGF::Vector3 position;
		std::string text;
		LGF::Vector4 color;
		float worldUnitsPerPixel = 0.0f;
	};

	void InitializeGauge(Gauge& gauge, float y, const char* name, const LGF::Vector4& color);
	void UpdateGauge(Gauge& gauge, float value);
	void ResetPanelPlacement();
	void UpdatePanelTransform(const LGF::Vector3& wokBasePosition, const LGF::Vector3& cameraPosition);
	void DrawLabels() const;

#ifdef _DEBUG
	void DrawImGuiDebug(const LGF::Vector3& cameraToBasePanel, float defaultDistanceOffset);
	float cameraDistanceOffset_ = 0.0f;
#endif

	LGF::UIHandle AddPanel(const LGF::Vector3& position, const LGF::Vector2& size, const LGF::Vector4& color);
	std::size_t AddLabel(const LGF::Vector3& position, const std::string& text, const LGF::Vector4& color, float worldUnitsPerPixel);

	LGF::UIWorld uiWorld_;
	LGF::Font3D font_;
	LGF::UIHandle canvas_;
	std::array<Gauge, 4> gauges_;
	std::vector<Label> labels_;
	LGF::UITransform3D panelTransform_;
	LGF::Vector3 panelTranslation_{};
	LGF::Vector3 panelAngles_;
	float panelScale_ = 1.0f;
	bool isVisible_ = false;
};
