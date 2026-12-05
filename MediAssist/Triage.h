#pragma once
#include <iostream>
#include <string>
#include "Util.h"
using namespace std;

struct TriageResult {
    int department;
    int priority;
    int confidence;
    bool redFlag;
    string reasons;      // separated by "~"
};

struct Rule {
    string keyword;
    int department;
    int weight;
};

struct Flag {
    string keyword;
    int department;
};

struct Severity {
    string keyword;
    int priority;
};

class TriageEngine {
public:
    // Departments: 0 General Medicine, 1 Cardiology, 2 Neurology,
    //              3 Orthopedics, 4 Emergency, 5 Pediatrics
    TriageResult analyze(string symptoms, int age) {
        static const Rule rules[] = {
            {"fever", 0, 2}, {"cough", 0, 2}, {"cold", 0, 1}, {"flu", 0, 2},
            {"nausea", 0, 2}, {"stomach", 0, 2}, {"vomit", 0, 2}, {"fatigue", 0, 1},
            {"heart", 1, 3}, {"palpitation", 1, 3}, {"breath", 1, 2}, {"blood pressure", 1, 3},
            {"headache", 2, 3}, {"migraine", 2, 3}, {"numb", 2, 3}, {"tingling", 2, 3},
            {"memory", 2, 2}, {"confusion", 2, 3}, {"seizure", 2, 4}, {"vision", 2, 2},
            {"fracture", 3, 5}, {"bone", 3, 3}, {"joint", 3, 3}, {"knee", 3, 3},
            {"back pain", 3, 3}, {"sprain", 3, 4}, {"shoulder", 3, 2}, {"muscle", 3, 2},
            {"bleed", 4, 4}, {"accident", 4, 4}, {"unconscious", 4, 5}, {"burn", 4, 3},
            {"poison", 4, 5}, {"fainted", 4, 3}, {"injur", 4, 3}, {"choking", 4, 5},
            {"child", 5, 3}, {"infant", 5, 4}, {"baby", 5, 4}, {"toddler", 5, 4},
            {"vaccin", 5, 3}, {"kid", 5, 3}
        };

        static const Flag flags[] = {
            {"not breathing", 4}, {"unconscious", 4}, {"severe bleeding", 4},
            {"poison", 4}, {"choking", 4}, {"chest pain", 1}, {"heart attack", 1},
            {"stroke", 2}, {"seizure", 2}
        };

        static const Severity levels[] = {
            {"severe", 2}, {"high fever", 2}, {"worst", 2}, {"intense", 2},
            {"persistent", 3}, {"moderate", 3}, {"days", 3}, {"week", 3}
        };

        string text = toLowerText(symptoms);
        TriageResult result;
        result.department = 0;
        result.priority = 4;
        result.confidence = 0;
        result.redFlag = false;
        result.reasons = "";

        int scores[6] = { 0, 0, 0, 0, 0, 0 };
        int total = 0;
        int ruleCount = sizeof(rules) / sizeof(rules[0]);
        int flagCount = sizeof(flags) / sizeof(flags[0]);
        int levelCount = sizeof(levels) / sizeof(levels[0]);

        for (int index = 0; index < ruleCount; index++) {
            if (text.find(rules[index].keyword) != string::npos) {
                scores[rules[index].department] += rules[index].weight;
                total += rules[index].weight;
                appendPart(result.reasons, "Matched '" + rules[index].keyword + "' (weight "
                    + to_string(rules[index].weight) + ")");
            }
        }

        if (total > 0) {
            int best = 0;
            for (int dept = 1; dept < 6; dept++) {
                if (scores[dept] > scores[best]) {
                    best = dept;
                }
            }
            result.department = best;
            result.confidence = scores[best] * 100 / total;
        }
        else {
            appendPart(result.reasons, "No specific symptom keywords found, defaulting to General Medicine");
        }

        for (int index = 0; index < flagCount; index++) {
            if (text.find(flags[index].keyword) != string::npos) {
                if (!result.redFlag) {
                    result.department = flags[index].department;
                }
                result.redFlag = true;
                appendPart(result.reasons, "Red flag: '" + flags[index].keyword + "' needs urgent handling");
            }
        }

        if (result.redFlag) {
            result.priority = 1;
            if (result.confidence < 90) {
                result.confidence = 90;
            }
        }
        else {
            for (int index = 0; index < levelCount; index++) {
                if (text.find(levels[index].keyword) != string::npos && levels[index].priority < result.priority) {
                    result.priority = levels[index].priority;
                    appendPart(result.reasons, "Severity cue '" + levels[index].keyword + "' sets priority P"
                        + to_string(levels[index].priority));
                }
            }
        }

        if (age >= 65 && result.priority > 1) {
            result.priority--;
            appendPart(result.reasons, "Age 65 or over, priority raised one level");
        }
        if (age > 0 && age <= 5 && result.priority > 1) {
            result.priority--;
            appendPart(result.reasons, "Infant or very young child, priority raised one level");
        }
        if (age > 0 && age <= 12 && !result.redFlag && result.department == 0) {
            result.department = 5;
            appendPart(result.reasons, "Child aged 12 or under, routed to Pediatrics");
        }

        return result;
    }
};
