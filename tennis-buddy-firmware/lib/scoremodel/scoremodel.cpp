#include "scoremodel.hpp"

void TennisMatchModel::registerPoint(const Player scoringPlayer) {
    computePoint(scoringPlayer);
}

TennisMatchModel::MatchSummary TennisMatchModel::getMatchSummary() {
    return summary;
}

std::string TennisMatchModel::gameScoreToString(GameScore gameScore) {
    switch (gameScore) {
        case GameScore::LOVE:
            return "LV";
        case GameScore::AD:
            return "AD";
        case GameScore::S_15:
            return "15";
        case GameScore::S_30:
            return "30";
        case GameScore::S_40:
            return "40";
        default:
            return "N/A";
    }
}

TennisMatchModel::TennisMatchModel() {
    summary.sets[0].isActive = true;
}

void TennisMatchModel::computePoint(const Player scoringPlayer) {
    if (summary.sets[summary.currentSet].isTieBreakActive) {
        computeTieBreakPoint(scoringPlayer);
    } else {
        computeGamePoint(scoringPlayer);
    }
}

void TennisMatchModel::computeGamePoint(const Player scoringPlayer) {
    auto& winnerGameScore = scoringPlayer == Player::PLAYER1 ? summary.currentGameP1 : summary.currentGameP2;
    auto& loserGameScore = scoringPlayer == Player::PLAYER1 ? summary.currentGameP2 : summary.currentGameP1;

    switch (winnerGameScore) {
        case GameScore::LOVE:
            winnerGameScore = GameScore::S_15;
            break;
        case GameScore::S_15:
            winnerGameScore = GameScore::S_30;
            break;
        case GameScore::S_30:
            winnerGameScore = GameScore::S_40;
            break;
        case GameScore::S_40:
            if (loserGameScore == GameScore::S_40) {
                winnerGameScore = GameScore::AD;
                loserGameScore = GameScore::S_40;
            } else if (loserGameScore == GameScore::AD) {
                loserGameScore = GameScore::S_40;
            } else {
                winnerGameScore = GameScore::LOVE;
                loserGameScore = GameScore::LOVE;
                computeGame(scoringPlayer);
            }
            break;
        case GameScore::AD:
            winnerGameScore = GameScore::LOVE;
            loserGameScore = GameScore::LOVE;
            computeGame(scoringPlayer);
            break;
    }
}

void TennisMatchModel::computeTieBreakPoint(const Player scoringPlayer) {
    if (scoringPlayer == Player::PLAYER1) {
        summary.sets[summary.currentSet].tieBreakScoreP1++;
    } else {
        summary.sets[summary.currentSet].tieBreakScoreP2++;
    }

    if (isTieBreakFinished(summary.sets[summary.currentSet].tieBreakScoreP1,
                           summary.sets[summary.currentSet].tieBreakScoreP2)) {
        if (summary.currentSet < summary.sets.size()) {
            summary.currentSet++;
            summary.sets[summary.currentSet].isActive = true;
        } else {
            // Match is finished
        }
    }
}

bool TennisMatchModel::isSetFinished(const unsigned char scoreA, const unsigned char scoreB) {
    return (scoreA == 6 && 6 - scoreB >= 2) ||
           (scoreB == 6 && 6 - scoreA >= 2) ||
           (scoreA == 7 && scoreB == 5) ||
           (scoreB == 7 && scoreA == 5);
}

bool TennisMatchModel::isTieBreakSet(const unsigned char scoreA, const unsigned char scoreB) {
    return (scoreA == 6 && scoreB == 6) ||
           (scoreB == 6 && scoreA == 6);
}

bool TennisMatchModel::isTieBreakFinished(const unsigned char scoreA, const unsigned char scoreB) {
    return (scoreA >= 7 && scoreA - scoreB >= 2) ||
           (scoreB >= 7 && scoreB - scoreA >= 2) ||
           scoreA == 10 || scoreB == 10;
}

void TennisMatchModel::computeGame(const Player scoringPlayer) {
    auto& currentSet = summary.sets[summary.currentSet];

    if (scoringPlayer == Player::PLAYER1) {
        currentSet.scoreP1++;
    } else {
        currentSet.scoreP2++;
    }

    if (isTieBreakSet(currentSet.scoreP1, currentSet.scoreP2)) {
        currentSet.isTieBreakActive = true;
        return;
    }

    if (isSetFinished(currentSet.scoreP1, currentSet.scoreP2)) {
        if (summary.currentSet < summary.sets.size() - 1) {
            summary.currentSet++;
            summary.sets[summary.currentSet].isActive = true;
        } else {
            // end of match!
            return;
        }
    }
}

void TennisMatchModel::reset() {
    summary = MatchSummary{};
}
