#pragma once

#include "JudgeMan.h"

class CookingSystem;

// =========================================================
// 審査員周り管理クラス
// 評価結果の取得や、審査員の状態管理などを行う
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

	JudgeMan* GetJudgeMan() const { return judgeMan_.get(); }

	/// <summary>
	/// 最後に審査した評価結果を取得
	/// </summary>
	const CookingParameters::JudgeEvaluation& GetLatestEvaluation() const { return latestEvaluation_; }

private:
	// =========================================================
	// Member Variables
	// =========================================================

	// インスタンス
	std::unique_ptr<JudgeMan> judgeMan_;
	
	// 最新の評価結果
	CookingParameters::JudgeEvaluation latestEvaluation_{};

};

