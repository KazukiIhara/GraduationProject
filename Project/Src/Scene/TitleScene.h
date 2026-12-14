#pragma once
#include "GameApp.h"
class TitleScene : public GameApp::Scene {
public:
	explicit TitleScene(const InitData& init);

protected:
	void Update();
	void Draw() const;

private:
	LGF::DebugCamera3D camera_;
	LGF::DirectionalLight light_;
	LGF::Ground3D ground_;
	LGF::Grid3D grid_;

	LGF::Font2DDrawOptions font2dDrawOptions_;
	LGF::Font2D title_;

	LGF::Sprite backScreenSprite_;
	LGF::Texture texture_;
};

