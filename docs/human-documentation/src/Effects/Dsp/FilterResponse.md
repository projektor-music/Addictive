# FilterResponse

The filter's statics and exact response, moved out of `FilterEffect` so an insert can use them without an `EffectProcessor`, and prepared so a many-harmonic response pays one `tan` per harmonic.
