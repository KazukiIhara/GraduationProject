#pragma once

#include "LGF/Collision/ColliderWorld.h"
#include "LGF/Physics.h"
#include "Stage/StageObject.h"

// =========================================================
// ステージを構成するオブジェクト・コライダーの管理クラス
// =========================================================
class StageManager {
public:
	StageManager(const std::string& jsonFilePath, LGF::Physics::PhysicsWorld& physicsWorld1, LGF::Physics::PhysicsWorld& physicsWorld2);
	~StageManager();

	/// <summary>
	/// 初期化処理
	/// </summary>
	/// <param name="colliderWorld"></param>
	void Initialize(const std::string& jsonFilePath);

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update();

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw();

	/// <summary>a
	/// デバッグ描画処理
	/// </summary>
	void DrawImGuiDebug();

	/* JSON読み込み用 */

	/// <summary>
	/// モデルのあるパスを取得
	/// </summary>
	/// <param name="type"></param>
	/// <param name="name"></param>
	/// <returns></returns>
	std::string GetModelPath(const std::string& type, const std::string& name);

	// =========================================================
	// Accessor
	// =========================================================

	/// <summary>
	/// 中華レンジ（コンロ）の位置を取得
	/// </summary>
	const LGF::Vector3& GetChineseRangePosition() const { return positionChineseRange_; }

private:
	// =========================================================
	// Constants
	// =========================================================


	// =========================================================
	// Member Variables
	// =========================================================

	// 中華レンジの位置
	LGF::Vector3 positionChineseRange_ = { 0.0f, 1.0f, 0.0f };

	LGF::Physics::PhysicsWorld& physicsWorld1_;
	LGF::Physics::PhysicsWorld& physicsWorld2_;

	// ステージオブジェクトのリスト
	std::vector<std::unique_ptr<StageObject>> objects_;

	// 部類オブジェクトハンドル
	std::vector<LGF::Physics::StaticObjectHandle> staticPhysicsHandles1_;
	std::vector<LGF::Physics::StaticObjectHandle> staticPhysicsHandles2_;
	
	// 物理ワールドから取得した静的オブジェクトの状態を保持（デバッグ表示に使用）
	std::vector<LGF::Physics::StaticObjectState> staticObjectStates1_;
	std::vector<LGF::Physics::StaticObjectState> staticObjectStates2_;
	
	// プレイヤーのインタラクト用センサー
	LGF::Collision::ColliderHandle colliderHandleInteractionSensor_;
};
