# t6 — The bend-down range reads negative and drags the other way

Plan 6 of the set t1..t9, run in order t1 → t9.

## Status

- Finished: chapters 1–3 done (86bf068, f5f134a, 17d0640).
- Drift: none found at writing (2026-12-06).

## Decisions

- The bend-down field shows its range with a minus sign ("-12 st") and drags the other way, down for a deeper bend, while storage keeps the positive number `VoicePool` reads.
- Typing into it takes the negative number, since the popup clamps typed text to the presented −48..0 range.
- Both range fields grow from 34 to 44 px so "-48 st" fits with its 4 px text inset, and the wheel section grows from 90 to 100 px to hold them.

## Files to be touched

| File | Change |
|---|---|
| `src/Core/Parameters/MirroredEditableParameter.h/.cpp` | new |
| `src/Keyboard/KeyboardStripComponent.h/.cpp` | the bend-down field binds the mirror |
| `src/Graphics/Configs/ConfigFactory.cpp` | wheel section 100, range label 44 |
| `res/manual/keyboard.md` | the minus sign |
| `docs/structure.md` | the new file |
| `docs/human-documentation/src/Core/Parameters/MirroredEditableParameter.md` | new |

## 1. MirroredEditableParameter

An adapter presents another EditableParameter negated, so any widget shows and drags it as a negative value.

- [x] Create the pair with `python scripts/new_file.py --name MirroredEditableParameter --type cpp --dest src/Core/Parameters`:

  ```cpp
  #include <JuceHeader.h>
  #include "EditableParameter.h"

  /**
      EditableParameter presenting `inner` negated: range -end..-start, value 1 - inner's, text with a minus sign.

      Exists for a quantity stored positive but read as a direction, the pitch bend's downward range.

      Threading and listeners are inner's: every call forwards. Holds `inner` by reference; it must outlive this adapter.
  */
  class MirroredEditableParameter final : public EditableParameter
  {
  public:
      explicit MirroredEditableParameter(EditableParameter& innerToMirror);

      [[nodiscard]] juce::String getName(int maximumLength) const override;          // inner's
      [[nodiscard]] juce::String getLabel() const override;                           // inner's
      [[nodiscard]] juce::String getFieldLabel() const override;                      // inner's
      [[nodiscard]] juce::NormalisableRange<float> getNormalisableRange() const override; // { -end, -start, interval }
      [[nodiscard]] juce::String getTextForValue(float normalised, int maximumLength) const override; // "-" + inner's text, "0" stays "0"
      [[nodiscard]] float convertTo0to1(float plain) const override;                  // 1 - inner.convertTo0to1(-plain)
      [[nodiscard]] float getValue() const override;                                   // 1 - inner's
      [[nodiscard]] float getDefaultValue() const override;                            // 1 - inner's
      [[nodiscard]] juce::String getStorageId() const override;                        // inner's
      void beginChangeGesture() override;                                             // inner's
      void setValueNotifyingHost(float normalised) override;                          // inner.setValueNotifyingHost(1 - normalised)
      void endChangeGesture() override;                                               // inner's
      void addChangeListener(EditableParameter::Listener* listener) override;         // inner's
      void removeChangeListener(EditableParameter::Listener* listener) override;      // inner's

  private:
      EditableParameter& inner;

      JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MirroredEditableParameter)
  };
  ```

- [x] `getTextForValue` returns `inner.getTextForValue(1 - normalised, maximumLength)` with a leading `-` unless that text parses to zero.
- [x] Not testable: a forwarding adapter whose behaviour is read off its implementation (testing rule 1).
- [x] Commit `feat(core): an editable parameter that presents another negated`.

## 2. The keyboard strip

- [x] `KeyboardStripComponent.h` gains `std::unique_ptr<MirroredEditableParameter> bendDownMirror;` after `bendDownEditable`; the constructor builds it over `*bendDownEditable` and binds `bendDownLabel` to it.
- [x] `ConfigFactory.cpp` `KeyboardStripConfig`: `wheelSectionWidth` 90 → 100 and `rangeLabelWidth` 34 → 44.
- [x] Not testable: drag feel and layout.
- [x] Commit `feat(keyboard): bend down reads negative and drags down for a deeper bend`.

## Layout spec — wheel section at every window size

- Section 100 px: range column 44, gap 6, pitch wheel 20, gap 6, mod wheel 20, 4 px spare as before (96 + 4).
- Range field 44 × 22, margin 2 → border 40 × 18; "-48 st" in Main 12 measures at most 31 px, leaving at least 4.5 px each side.
- "48 st" (27 px) on the bend-up field sits in the same box, so both fields share one size.
- The keys area gives up the 10 px, less than one 18 px white key, so at the 1300 px minimum it loses at most part of its last key.

## 3. Docs and checks

- [x] `res/manual/keyboard.md`: where the two range fields are described, add "The lower one shows the downward range as a negative number and drags down for a deeper bend."
- [x] `docs/structure.md`: list `MirroredEditableParameter.h/.cpp` under `src/Core/Parameters/`.
- [x] Create `docs/human-documentation/src/Core/Parameters/MirroredEditableParameter.md`: why storage stays positive (`VoicePool::bendSemitones` reads it unchanged) while the field reads negative; run `python scripts/check_doc_links.py`.
- [x] Run `python scripts/run_unit_tests.py --filter LayoutLintTests` behind the banner; it passes.
- [x] Commit `docs: the negative bend-down field`.
