#pragma once
#include "LGF/Graphics/Sprite.h"
#include "LGF/Graphics/Font2D.h"

/// <summary>
/// UIの基底クラス
/// </summary>
class BaseUI
{
public:

	BaseUI() = default;

	virtual ~BaseUI() = default;


	virtual void Initialize() = 0;

	virtual void Update() = 0;

	virtual void Draw() const = 0;

protected:

	LGF::Texture texture_;
	LGF::Sprite sprite_;

	LGF::Font2DDrawOptions font2dDrawOptions_;
	LGF::Font2D font2d_;

};

