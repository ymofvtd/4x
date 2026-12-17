# City economy impact

Maximizing all **43 buildings** costs **24,114,095,568 resources** and takes **5,319d 03:06:20** of sequential construction. The resulting [building power](BuildingPower.md) is **26,550,000**.

Compared with the V1 data at Git revision `d248dd0`, [V2](../Steppe.json) adds 1,490,326,564 resources (6.59%) and 330d 13:10:44 of building time. The comparison found 63 changed prices and 61 changed durations, all on Stone Quarry, Iron Mine and Gold Mine. Every other original field except the version is unchanged.

## Production buildings

For each level, the reference is the higher of HQ and Academy for each measure independently. Prices and times round up to whole units at the floor. The largest fractional remainders receive any units left after proportional scaling. Previously zero components stay zero and higher prices or times survive.

| Building | Cost floor | Time floor | L21 resources | L21 time | L21 production per hour |
| --- | ---: | ---: | ---: | ---: | ---: |
| Livestock Pasture | 40% | 40% | 254,000,000 | 42d 00:00:00 | 44,000 |
| Lumber Camp | 40% | 40% | 254,000,000 | 42d 00:00:00 | 44,000 |
| Stone Quarry | 50% | 50% | 317,500,000 | 52d 12:00:00 | 30,800 |
| Iron Mine | 45% | 45% | 285,750,000 | 47d 06:00:00 | 19,800 |
| Gold Mine | 55% | 55% | 349,250,000 | 57d 18:00:00 | 13,200 |

## Passive income and bottlenecks

The fixed-rate estimate divides each full cost by four completed level 21 producers. Resources accumulate together. The slowest resource sets the lower bound with these rates and no opening stock.

| Resource | V1 units | V2 units | Increase | Maximum per hour | Days at maximum | Replay waiting time |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Food | 7,318,562,723 | 7,847,704,999 | 529,142,276 | 176,000 | 1,857.9 | 0d 00:00:00 |
| Wood | 7,683,973,949 | 8,281,867,017 | 597,893,068 | 176,000 | 1,960.7 | 2d 23:50:05 |
| Stone | 4,130,771,549 | 4,339,033,233 | 208,261,684 | 123,200 | 1,467.5 | 0d 00:00:00 |
| Iron | 2,416,944,560 | 2,571,974,096 | 155,029,536 | 79,200 | 1,353.1 | 0d 00:00:00 |
| Gold | 1,073,516,223 | 1,073,516,223 | 0 | 52,800 | 847.2 | 0d 00:00:00 |

**Wood** takes longest at full output. A separate replay starts with the free HQ, 10,000 of each resource and no producers. It fills each unlocked slot, then advances all available buildings to that HQ level in catalog order, deferring unmet prerequisites. Each producer keeps its previous rate during construction. Jobs run one at a time, without gathering, packs, speedups or buffs.

All 902 paid jobs were affordable after waiting **2d 23:50:05** for passive income. Construction plus waiting took **5,322d 02:56:25** (459,831,385 seconds), up from 4,991d 11:31:47. The final two tiers account for 61.7% of construction. The long build timers remain in force. Parallel new placements and player choices can change elapsed time.

| HQ tier completed | Paid jobs | Cumulative construction | Cumulative waiting |
| ---: | ---: | ---: | ---: |
| 1 | 3 | 0d 00:00:09 | 0d 00:00:00 |
| 5 | 119 | 0d 05:05:49 | 1d 12:04:02 |
| 10 | 379 | 15d 10:08:54 | 2d 23:50:05 |
| 15 | 644 | 278d 00:42:20 | 2d 23:50:05 |
| 19 | 816 | 2,035d 03:06:20 | 2d 23:50:05 |
| 20 | 859 | 3,291d 03:06:20 | 2d 23:50:05 |
| 21 | 902 | 5,319d 03:06:20 | 2d 23:50:05 |

## Cost through level 21

Resource columns, time and power apply to **one instance**. The last column includes every permitted copy. The free starting HQ is included. Times use days and hours, minutes and seconds.

| Building | Copies | Food | Wood | Stone | Iron | Gold | One total | Time | Power | All copies |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Main Headquarters | 1 | 305,993,585 | 305,993,585 | 246,347,840 | 205,118,795 | 178,484,850 | 1,241,938,655 | 275d 10:58:45 | 3,000,000 | 1,241,938,655 |
| War Council | 1 | 161,877,652 | 121,470,641 | 80,945,429 | 84,642,705 | 47,839,151 | 496,775,578 | 110d 04:23:33 | 1,500,000 | 496,775,578 |
| Embassy | 1 | 158,055,319 | 183,380,409 | 81,496,689 | 28,033,686 | 45,809,464 | 496,775,567 | 110d 04:23:33 | 800,000 | 496,775,567 |
| Academy | 1 | 215,267,532 | 250,812,425 | 182,824,315 | 173,166,185 | 191,962,950 | 1,014,033,407 | 195d 14:51:18 | 2,500,000 | 1,014,033,407 |
| Commander's Hall | 1 | 155,454,174 | 133,985,733 | 90,710,892 | 69,083,903 | 47,540,865 | 496,775,567 | 110d 04:23:33 | 1,200,000 | 496,775,567 |
| Treasury | 1 | 98,815,264 | 150,748,018 | 130,091,143 | 54,689,492 | 62,431,617 | 496,775,534 | 110d 04:23:33 | 750,000 | 496,775,534 |
| Warehouse | 1 | 112,550,090 | 212,044,733 | 139,080,990 | 33,099,727 | 0 | 496,775,540 | 110d 04:23:33 | 400,000 | 496,775,540 |
| Barracks | 1 | 183,685,870 | 137,831,734 | 80,455,544 | 80,453,483 | 14,348,920 | 496,775,551 | 110d 04:23:33 | 600,000 | 496,775,551 |
| Stables | 1 | 223,292,722 | 122,815,264 | 55,763,999 | 75,357,862 | 19,545,709 | 496,775,556 | 110d 04:23:33 | 700,000 | 496,775,556 |
| Archery Range | 1 | 118,904,296 | 226,105,165 | 68,432,604 | 62,516,747 | 20,816,744 | 496,775,556 | 110d 04:23:33 | 600,000 | 496,775,556 |
| Mounted Archery Camp | 1 | 182,676,372 | 151,555,577 | 55,695,752 | 75,707,983 | 31,139,894 | 496,775,578 | 110d 04:23:33 | 850,000 | 496,775,578 |
| Siege Workshop | 1 | 84,538,615 | 181,920,913 | 116,231,047 | 95,065,045 | 19,019,941 | 496,775,561 | 110d 04:23:33 | 850,000 | 496,775,561 |
| Blacksmith | 1 | 85,889,629 | 161,009,607 | 110,270,099 | 112,770,034 | 26,836,159 | 496,775,528 | 110d 04:23:33 | 700,000 | 496,775,528 |
| Hospital | 1 | 209,903,244 | 143,490,873 | 76,884,267 | 20,475,737 | 46,021,446 | 496,775,567 | 110d 04:23:33 | 750,000 | 496,775,567 |
| Scout Camp | 1 | 167,225,709 | 196,802,098 | 68,788,313 | 44,281,781 | 19,677,622 | 496,775,523 | 110d 04:23:33 | 350,000 | 496,775,523 |
| Training Grounds | 1 | 206,913,109 | 131,118,923 | 79,435,345 | 62,047,904 | 17,260,253 | 496,775,534 | 110d 04:23:33 | 700,000 | 496,775,534 |
| Watchtower | 1 | 111,462,618 | 162,395,594 | 152,811,417 | 57,375,533 | 12,730,504 | 496,775,666 | 110d 04:23:33 | 1,000,000 | 496,775,666 |
| Livestock Pasture | 4 | 0 | 327,499,124 | 120,877,625 | 48,398,766 | 0 | 496,775,515 | 110d 04:23:33 | 100,000 | 1,987,102,060 |
| Lumber Camp | 4 | 327,499,124 | 0 | 120,877,625 | 48,398,766 | 0 | 496,775,515 | 110d 04:23:33 | 100,000 | 1,987,102,060 |
| Stone Quarry | 4 | 261,868,583 | 299,187,987 | 0 | 59,912,824 | 0 | 620,969,394 | 137d 17:29:26 | 500,000 | 2,483,877,576 |
| Iron Mine | 4 | 203,058,293 | 203,058,276 | 152,755,888 | 0 | 0 | 558,872,457 | 123d 22:56:30 | 400,000 | 2,235,489,828 |
| Gold Mine | 4 | 210,282,657 | 245,936,677 | 128,672,662 | 98,174,339 | 0 | 683,066,335 | 151d 12:02:24 | 500,000 | 2,732,265,340 |
| Marketplace | 1 | 154,938,566 | 174,014,550 | 87,063,154 | 29,021,890 | 51,737,385 | 496,775,545 | 110d 04:23:33 | 450,000 | 496,775,545 |
| Caravan Station | 1 | 165,592,197 | 165,592,196 | 74,293,574 | 39,936,412 | 51,361,171 | 496,775,550 | 110d 04:23:33 | 500,000 | 496,775,550 |
| Workshop | 1 | 127,401,709 | 195,155,105 | 89,199,825 | 68,056,100 | 16,962,778 | 496,775,517 | 110d 04:23:33 | 400,000 | 496,775,517 |
| Festival Grounds | 1 | 225,450,378 | 140,830,250 | 56,496,319 | 14,082,362 | 59,916,236 | 496,775,545 | 110d 04:23:33 | 400,000 | 496,775,545 |
| Tavern | 1 | 192,840,029 | 172,385,323 | 65,860,568 | 20,532,343 | 45,157,271 | 496,775,534 | 110d 04:23:33 | 550,000 | 496,775,534 |
| Migration Camp | 1 | 188,141,692 | 157,680,045 | 57,118,908 | 46,919,607 | 46,915,293 | 496,775,545 | 110d 04:23:33 | 600,000 | 496,775,545 |

## Runtime rules and migration

[SteppeAttributes.cpp](../Steppe/Source/Steppe/SteppeAttributes.cpp) reads completed levels from logical plots. An unfinished placement has level zero. An upgrade keeps its prior output and power. Pending power is the sum of target minus current power across active jobs. Each row in the HUD groups one design and one completed level, with a per-instance next gain. Additional systems can publish replacement category totals through `PublishPower`. They must restore their own state on load.

The overview counts buildings allowed at the current HQ, including producer slots. Development is the fraction of all 903 possible levels completed, expressed as a whole percent. New placements each have their own timer. Only upgrades share a single queue. Warehouse protection is the smaller of available stock and the configured per-resource protection. It does not cap production. Potential resources include owned packs and exclude pending overflow rewards.

Each modifier source replaces its contribution through `PublishModifiers`. Flat changes apply first, then additive percentages, with one rounding step for hourly income. Construction divides duration by one plus the total speed bonus and rounds up to whole seconds. Prices round per resource. Active effects expire at a UTC boundary, including during offline settlement. The sandbox boost lasts five minutes and grants +25% production, +100% build speed and a 10% construction discount. No live research, commander or territory bonus is assumed. Unimplemented metrics remain unavailable.

[SteppeCitySave.cpp](../Steppe/Source/Steppe/SteppeCitySave.cpp) upgrades the snapshot revision to 5 inside the existing V4 slot names. Active jobs keep their ID, remaining time and last settlement time. New jobs record their paid resource amounts and duration. Older jobs lack receipts, so deliveries use the target row and the progress bar uses the larger of the current duration and remaining time. These fallbacks affect presentation only. Power is recomputed after load, without a grant or notification.

## Reproducing the report

Run `python Steppe/Tools/BalanceReport.py` in a Git checkout containing the V1 revision to validate the comparison and regenerate both tables. Use `python Steppe/Tools/GenerateBalance.py` to validate the current data without reading history. The optional `--update` flag applies the configured floors and regenerates all power entries in place.
