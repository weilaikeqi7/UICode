# Product schema contract

Each `<product>.json` file declaratively describes the UnifiedBSHost controls for one product. The Qt shell renders these controls and the worker executes their actions. Product-specific Python is only needed for behavior that cannot be expressed as the steps below.

## Top level

```json
{
  "product": "bs7535",
  "title": "BS7535",
  "defaults": {
    "language": 0,
    "playback_view": 1,
    "first_screen": 0,
    "port": 29342,
    "auto_reply": true,
    "closed_loop": true,
    "auto_refresh": true,
    "result_code": 0,
    "in_menu": 1
  },
  "launch_options": [],
  "policies": [],
  "result_options": [],
  "left_tabs": [],
  "remote_controls": [],
  "status_controls": [],
  "view_controls": [],
  "log_controls": []
}
```

`launch_options`, `policies`, `result_options`, tabs, groups and controls are arrays. Every control has a stable unique `id`, `type`, and `label`.

Supported control types:

- `button`: executes `action`.
- `spin`: numeric input with `min`, `max`, `step`, `default`.
- `entry`: text or numeric text input with `default`.
- `slider`: numeric input with `min`, `max`, `step`, `default`.
- `check`: boolean input with `default`; may include `policy` for worker policy fields.
- `select`: `options` array of `{value,label}` and `default`.
- `text`: read-only text area with `source` such as `coverage`, `reticle`, or `state`.

A button action is an array of steps. Values may reference the current value of another control with `{"control":"control_id"}`. Nested dictionaries/lists are resolved recursively.

## Action steps

- `{"op":"notify","struct":"UiNotification...","values":{...},"msg":"MSG_4_NOTIFY_..."}`
- `{"op":"key","code":0,"in_menu":1,"event":1}`
- `{"op":"menu","action":1,"option":0}`
- `{"op":"delay","seconds":0.05}`
- `{"op":"model","method":"reset_media_library","args":[],"kwargs":{}}`
- `{"op":"resource_paths","album":"...","thumb":"...","reticle":"...","translate":"..."}`
- `{"op":"response","msg":"MSG_4_RSP_...","struct":"UiResponse...","values":{...}}`
- `{"op":"reticle_overall","values":{...}}`
- `{"op":"reticle_update","entries":[]}`
- `{"op":"bad_frame","kind":"unknown|concrete|truncated"}`
- `{"op":"custom","name":"bs7535_full_hud"}` for a small documented adapter-specific composite action.

Allowed `model.method` values are restricted in `product_adapter.py`; schemas cannot call arbitrary Python.

## Compatibility requirements

- Preserve established tab order, group order, labels, defaults, ranges, options and action order.
- Preserve all global controls, remote actions, policy toggles, response selectors, log export/clear and view options.
- Assign a unique `parity_id` to every control; `schema.py` requires it to equal the control's `id`.
- Do not omit controls because they are read-only; represent them as `text` or `entry` with `readonly:true`.
- Known compatibility quirks may be preserved, but document them in the control's `note` field rather than silently changing behavior.
