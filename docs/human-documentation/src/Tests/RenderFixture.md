# RenderFixture

`RenderFixture::prepare()` exists so the null tests and the benchmark load a fixture identically: it was moved out of `NullTestRunner::render()` on 2026-10-06 when the benchmark became its second caller, because two copies of the domain-state-then-parameters load order would drift apart silently.
