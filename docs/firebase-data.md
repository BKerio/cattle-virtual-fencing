# Firebase Data Structure

The firmware uses three paths in the Realtime Database.

## `/zones` (read by the collar)

```json
{
  "zones": {
    "zone1": {
      "path": [
        { "lat": -1.28610, "lng": 36.81720 },
        { "lat": -1.28610, "lng": 36.81820 },
        { "lat": -1.28710, "lng": 36.81820 }
      ]
    }
  }
}
```

* A fence needs at least 3 points. Points after the 20th are ignored.
* Only the first zone is used.
* The indexes in `path` must be consecutive, starting at 0.
* Changes to a zone reach the collar in about a minute.

## `/settings` (read by the collar)

| Field | Example | Meaning |
|---|---|---|
| `buzzerDelay` | `"3 s"` | Gap between beeps in whole seconds, from 1 to 60 |

## `/cows/<COW_ID>` (written by the collar)

| Field | Type | Notes |
|---|---|---|
| `name`, `tag` | string | Written once, when the record is created |
| `latitude`, `longitude` | number | Updated only while there is a GPS fix |
| `speed` | number | km/h |
| `activity` | string | `Running`, `Moving`, `Grazing` or `Searching GPS...`, based on speed |
| `status` | string | `safe` or `breach` |
| `buzzer`, `motor` | boolean | `true` while the cow is outside the fence |
| `signal` | string | WiFi strength: `Strong`, `Medium` or `Weak` |
| `battery` | number | Fixed placeholder, not a measurement |

## Access

The collar signs in anonymously, so enable **Anonymous** under Authentication > Sign-in method in the Firebase console. Do not leave the database rules open to everyone: anyone who has the database URL could then move the fence or read the location.
