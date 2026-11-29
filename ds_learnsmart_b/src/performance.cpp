#ifndef LEARNSMART_PERFORMANCE_H
#define LEARNSMART_PERFORMANCE_H

#include <string>
#include <vector>
#include <cctype>
#include "bst.cpp"

// One saved quiz attempt. Attempts are assumed to be in chronological order.
struct Attempt {
    int attemptId;
    std::string topicId;
    int score;
    int totalMarks;
    std::string date;
};

enum class Band { NotAttempted, Strong, Good, NeedsImprovement, Weak };
enum class Trend { NotEnoughAttempts, Improving, Declining, Stable };

struct QuizResult {
    int score;
    int totalMarks;
    double percent;
};

struct TopicPerformance {
    std::string topicId;
    bool attempted = false;
    int attemptCount = 0;
    double average = 0.0;        // (marks obtained / total marks) * 100
    double latestPercent = 0.0;
    Band band = Band::NotAttempted;
    Trend trend = Trend::NotEnoughAttempts;
};

std::string bandName(Band band);
std::string trendName(Trend trend);

// 80-100 Strong, 60-79 Good, 40-59 Needs Improvement, below 40 Weak.
Band bandForAverage(double average);

// Compare answers letter-by-letter (case-insensitive). Missing answers count as wrong.
QuizResult scoreQuiz(const std::vector<char>& answerKey, const std::vector<char>& answers);

// Average over all attempts for one topic. Returns false if never attempted.
bool topicAverage(const std::vector<Attempt>& attempts, const std::string& topicId,
                  double& average);

// Band, average, latest score and trend for each topic in topicIds (same order).
std::vector<TopicPerformance> summarizePerformance(const std::vector<Attempt>& attempts,
                                                   const std::vector<std::string>& topicIds);

// Load every attempt into the score BST so range queries can run.
void indexAttempts(const std::vector<Attempt>& attempts, BST& index);

// ---------- implementation ----------

namespace {
double attemptPercent(const Attempt& a) {
    return a.totalMarks > 0 ? 100.0 * a.score / a.totalMarks : 0.0;
}
}  // namespace

std::string bandName(Band band) {
    switch (band) {
        case Band::Strong: return "Strong";
        case Band::Good: return "Good";
        case Band::NeedsImprovement: return "Needs Improvement";
        case Band::Weak: return "Weak";
        default: return "Not attempted";
    }
}

std::string trendName(Trend trend) {
    switch (trend) {
        case Trend::Improving: return "Improving";
        case Trend::Declining: return "Declining";
        case Trend::Stable: return "Stable";
        default: return "Not enough attempts to compare";
    }
}

Band bandForAverage(double average) {
    if (average >= 80.0) return Band::Strong;
    if (average >= 60.0) return Band::Good;
    if (average >= 40.0) return Band::NeedsImprovement;
    return Band::Weak;
}

QuizResult scoreQuiz(const std::vector<char>& answerKey, const std::vector<char>& answers) {
    QuizResult result{0, static_cast<int>(answerKey.size()), 0.0};
    size_t n = answerKey.size() < answers.size() ? answerKey.size() : answers.size();
    for (size_t i = 0; i < n; ++i) {
        if (std::toupper(static_cast<unsigned char>(answers[i])) ==
            std::toupper(static_cast<unsigned char>(answerKey[i]))) {
            ++result.score;
        }
    }
    result.percent = result.totalMarks > 0 ? 100.0 * result.score / result.totalMarks : 0.0;
    return result;
}

bool topicAverage(const std::vector<Attempt>& attempts, const std::string& topicId,
                  double& average) {
    long long obtained = 0;
    long long total = 0;
    for (const Attempt& a : attempts) {
        if (a.topicId == topicId) {
            obtained += a.score;
            total += a.totalMarks;
        }
    }
    if (total == 0) return false;
    average = 100.0 * static_cast<double>(obtained) / static_cast<double>(total);
    return true;
}

std::vector<TopicPerformance> summarizePerformance(const std::vector<Attempt>& attempts,
                                                   const std::vector<std::string>& topicIds) {
    std::vector<TopicPerformance> out;
    for (const std::string& id : topicIds) {
        TopicPerformance p;
        p.topicId = id;

        double avg = 0.0;
        if (topicAverage(attempts, id, avg)) {
            p.attempted = true;
            p.average = avg;
            p.band = bandForAverage(avg);
        }

        // Walk attempts in order; keep the last two scores for trend.
        double latest = 0.0;
        double previous = 0.0;
        for (const Attempt& a : attempts) {
            if (a.topicId != id) continue;
            previous = latest;
            latest = attemptPercent(a);
            ++p.attemptCount;
        }
        if (p.attemptCount > 0) p.latestPercent = latest;
        if (p.attemptCount < 2) {
            p.trend = Trend::NotEnoughAttempts;
        } else if (latest > previous) {
            p.trend = Trend::Improving;
        } else if (latest < previous) {
            p.trend = Trend::Declining;
        } else {
            p.trend = Trend::Stable;
        }
        out.push_back(p);
    }
    return out;
}

void indexAttempts(const std::vector<Attempt>& attempts, BST& index) {
    for (const Attempt& a : attempts) {
        index.insert(ScoreRecord{a.attemptId, a.topicId, attemptPercent(a)});
    }
}

#endif  // LEARNSMART_PERFORMANCE_H
