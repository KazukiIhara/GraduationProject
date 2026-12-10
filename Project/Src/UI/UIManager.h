#pragma once
#include "Reticle/ReticleUI.h"
#include "CookInteract/CookInteractUI.h"
#include "CookEnd/CookEndUI.h"
#include "OperationAction/OperationActionUI.h"
#include "OperationCook/OperationCookUI.h"
#include "CookingStatus/CookingStatusUI.h"
#include "CanTalk/CanTalkUI.h"
#include "InventoryUI.h"

#include <memory>

class Player;
class JudgeMan;
class CookingSystem;

//UI全てを管理するクラス
class UIManager
{
public:
	UIManager() = default;
	~UIManager() = default;

	void Initialize();
	void Update();
	void UpdateCookingStatus(const LGF::Vector3& wokBasePosition, const LGF::Vector3& cameraPosition, const CookingParameters& parameters, bool isVisible);
	void Draw() const;

	ReticleUI* GetReticleUI() const { return reticleUI_.get(); }
	CookInteractUI* GetCookInteractUI() const { return cookInteractUI_.get(); }
	CookEndUI* GetCookEndUI() const { return cookEndUI_.get(); }
	OperationActionUI* GetOperationActionUI() const { return operationActionUI_.get(); }
	OperationCookUI* GetOperationCookUI() const { return operationCookUI_.get(); }
	CanTalkUI* GetCanTalkUI() const { return canTalkUI_.get(); }

	void SetPlayer(Player* player);
	void SetCookingSystem(const CookingSystem* cookingSystem);
	void SetJudgeMan(JudgeMan* judgeMan);

private:

	std::unique_ptr<ReticleUI> reticleUI_;
	std::unique_ptr<CookInteractUI> cookInteractUI_;
	std::unique_ptr<CookEndUI> cookEndUI_;
	std::unique_ptr<OperationActionUI> operationActionUI_;
	std::unique_ptr<OperationCookUI> operationCookUI_;
	std::unique_ptr<CookingStatusUI> cookingStatusUI_;
	std::unique_ptr<CanTalkUI> canTalkUI_;
	std::unique_ptr<InventoryUI> inventoryUI_;
};

