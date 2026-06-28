#include <array>
#include <string>

class TennisMatchModel {
public:
    enum class Player {
        PLAYER1,
        PLAYER2
    };

    enum class GameScore {
        LOVE = 0,
        S_15,
        S_30,
        S_40,
        AD
    };

    struct Set {
        bool isActive{false};
        unsigned char scoreP1{0};
        unsigned char scoreP2{0};
        bool isTieBreakActive{false};
        unsigned char tieBreakScoreP1{0};
        unsigned char tieBreakScoreP2{0};
    };

    struct MatchSummary {
        GameScore currentGameP1{GameScore::LOVE};
        GameScore currentGameP2{GameScore::LOVE};
        unsigned char currentSet{0};
        std::array<Set, 5> sets{};
    };

    struct TieBreakConfig {
        unsigned char winningScore;
        unsigned char minDiff;
        unsigned char maxPoints;
    };
    
    struct MatchConfig {
        unsigned char totalSets;
        unsigned char maxDeuces;
        TieBreakConfig tieBreakConfig;
    };

    void registerPoint(const Player scoringPlayer);

    MatchSummary getMatchSummary();

    static std::string gameScoreToString(GameScore gameScore);

    TennisMatchModel();

    void reset();
private:
    void computePoint(const Player scoringPlayer);

    void computeGamePoint(const Player scoringPlayer);

    void computeTieBreakPoint(const Player scoringPlayer);

    bool isSetFinished(const unsigned char scoreA, const unsigned char scoreB);

    bool isTieBreakSet(const unsigned char scoreA, const unsigned char scoreB);

    bool isTieBreakFinished(const unsigned char scoreA, const unsigned char scoreB);

    void computeGame(const Player scoringPlayer);

    MatchSummary summary{};
};