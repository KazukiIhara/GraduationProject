#pragma once
#include "Reticle/ReticleUI.h"
#include "CookInteract/CookInteractUI.h"
#include "CookEnd/CookEndUI.h"

#include <memory>

class Player;

//UI全てを管理するクラス
class UIManager
{
public:
	UIManager() = default;
	~UIManager() = default;

	void Initialize();
	void Update();
	void Draw() const;

	ReticleUI* GetReticleUI() const { return reticleUI_.get(); }
	CookInteractUI* GetCookInteractUI() const { return cookInteractUI_.get(); }
	CookEndUI* GetCookEndUI() const { return cookEndUI_.get(); }

	void SetPlayer(Player* player);

private:

	std::unique_ptr<ReticleUI> reticleUI_;
	std::unique_ptr<CookInteractUI> cookInteractUI_;
	std::unique_ptr<CookEndUI> cookEndUI_;

};

