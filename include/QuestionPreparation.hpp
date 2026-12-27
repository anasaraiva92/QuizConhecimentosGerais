#ifndef QUIZ_QUESTION_PREPARATION_HPP
#define QUIZ_QUESTION_PREPARATION_HPP
#include <utility>
#include <string>
namespace quiz {
inline bool isQuestionRepeatCommand(
    const std::string& text
) {
    return text == "R" || text == "r";
}
template<
    class ReadLine,
    class IsEnded,
    class Notify,
    class Repeat
>
bool awaitQuestionReadyImpl(
    bool enabled,
    bool repeatEnabled,
    ReadLine&& readLine,
    IsEnded&& ended,
    Notify&& notify,
    Repeat&& repeat
) {
    if (!enabled) {
        return true;
    }
    for (;;) {
        const auto input = readLine();
        if (ended() ||
            !input.hasLine() ||
            input.endOfInputAfterLine) {
            return false;
        }
        if (input.text.empty()) {
            return true;
        }
        if (repeatEnabled &&
            isQuestionRepeatCommand(input.text)) {
            repeat();
            continue;
        }
        notify();
    }
}
template<class ReadLine, class IsEnded, class Notify>
bool awaitQuestionReady(
    bool enabled,
    ReadLine&& readLine,
    IsEnded&& ended,
    Notify&& notify
) {
    return awaitQuestionReadyImpl(
        enabled,
        false,
        std::forward<ReadLine>(readLine),
        std::forward<IsEnded>(ended),
        std::forward<Notify>(notify),
        [] {}
    );
}
template<
    class ReadLine,
    class IsEnded,
    class Notify,
    class Repeat
>
bool awaitQuestionReady(
    bool enabled,
    ReadLine&& readLine,
    IsEnded&& ended,
    Notify&& notify,
    Repeat&& repeat
) {
    return awaitQuestionReadyImpl(
        enabled,
        true,
        std::forward<ReadLine>(readLine),
        std::forward<IsEnded>(ended),
        std::forward<Notify>(notify),
        std::forward<Repeat>(repeat)
    );
}
enum class QuestionReadyNotice {
    InvalidCommand,
    SpeechIncomplete,
    ManualConfirmed
};
template<
    class ReadLine,
    class IsEnded,
    class Notify,
    class Repeat
>
bool awaitQuestionReadyAfterSpeech(
    bool speechCompleted,
    ReadLine&& readLine,
    IsEnded&& ended,
    Notify&& notify,
    Repeat&& repeat
) {
    bool ready = speechCompleted;
    for (;;) {
        const auto input = readLine();
        if (
            ended() ||
            !input.hasLine() ||
            input.endOfInputAfterLine
        ) {
            return false;
        }
        if (input.text.empty()) {
            if (ready) {
                return true;
            }
            notify(
                QuestionReadyNotice::SpeechIncomplete
            );
            continue;
        }
        if (isQuestionRepeatCommand(input.text)) {
            ready = repeat();
            continue;
        }
        if (
            !ready &&
            (
                input.text == "C" ||
                input.text == "c"
            )
        ) {
            ready = true;
            notify(
                QuestionReadyNotice::ManualConfirmed
            );
            continue;
        }
        if (!ready) {
            notify(
                QuestionReadyNotice::SpeechIncomplete
            );
        }
        else {
            notify(
                QuestionReadyNotice::InvalidCommand
            );
        }
    }
}
}
#endif
