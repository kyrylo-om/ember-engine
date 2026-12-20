export module ember.animation:easing;

import ember.ecs;

export namespace ember::animation
{

/// Returns how far a value has changed when a part of the time has passed.
/// @param easing Curve of the change.
/// @param progress Part of the time that has passed, from 0 to 1; values outside are clamped.
/// @return Part of the change, 0 at the start and 1 at the end. `BackOut` and `ElasticOut`
///         go a little beyond 1 on the way.
float ease(ecs::Easing easing, float progress);

} // namespace ember::animation
