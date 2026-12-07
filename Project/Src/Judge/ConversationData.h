#pragma once

#include <string>
#include <vector>
#include <unordered_map>

namespace ConversationData {

	// 通常時の会話データ
    inline const std::unordered_map<std::string, std::vector<std::string_view>> demos = {
        {
            "demoA", {
                "チャーハンとは、\n米と炎の真剣勝負である！",
                "フライパンを恐れるな、\n己の腕を信じろ！",
                "さあ、今日も米粒一つ残さず\n炒め上げるのだ！！！"
            }
        },
        {
            "demoB", {
                "おい、そこの若者よ",
                "わしにチャーハンを\nもってこい！！！"
            }
        },
        {
            "demoC", {
                "よいか！\n火加減こそが料理の命！！",
                "パラパラの向こう側に",
                "真実があるということを\n忘れるな！"
            }
        }
    };

	// プレイヤーが話を中断したときの会話データ
	inline const std::unordered_map<std::string, std::vector<std::string_view>> interrupted = {
		{
			"interruptedA", {
				"何をそう焦る！"
			}
		},
		{
			"interruptedB", {
				"話の途中でどこへ行く！"
			}
		},
		{
			"interruptedC", {
				"失礼なやつめ！"
			}
		}
	};

	// 審査導入の会話データ
	inline const std::unordered_map<std::string, std::vector<std::string_view>> introduction = {
		{
			"introductionA", {
				"ほう、チャーハンを持ってきたか",
				"早速いただくとしよう"
			}
		}
	};

	// 評価結果の会話データ
	inline const std::unordered_map<std::string, std::vector<std::string_view>> rating = {
		{
			"rateS", {
				"なんと...！素晴らしい！！！",
				"「チャーハンマスター」\nの称号を与えよう！"
			}
		},
		{
			"rateA", {
				"うむ、なかなかの腕前だ！",
				"さらに研鑽を積み、\n「チャーハンマスター」を目指せ！"
			}
		},
		{
			"rateB", {
				"悪くはないが、\nまだまだ精進が必要だな。",
				"一応合格とするが、\nさらに高見を目指せ！"
			}
		},
		{
			"rateC", {
				"これはひどい…",
				"不合格だ！\nもう一度出直してこい！"
			}
		}
	};

}