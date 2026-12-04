#pragma once

#include "JudgeMan.h"
#include "JudgeTable.h"

class CookingSystem;

// =========================================================
// 審査員周り管理クラス
// =========================================================
class JudgeManager
{
public:
	// =========================================================
	// Public Methods
	// =========================================================

	/// <summary>
	/// コンストラクタ
	/// </summary>
	JudgeManager();

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update(const Player* player, const LGF::DebugCamera3D& camera, CookingSystem* cookingSystem = nullptr);

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw() const;

	/// <summary>
	/// ImGuiデバッグ描画
	/// </summary>
	void DrawImGuiDebug();

	JudgeMan* GetJudgeMan() const { return man_.get(); }

private:
	// =========================================================
	// Member Variables
	// =========================================================

	// インスタンス
	std::unique_ptr<JudgeMan> man_;
	std::unique_ptr<JudgeTable> table_;
	
};

