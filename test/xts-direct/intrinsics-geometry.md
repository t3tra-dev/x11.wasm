# Xt8 geometry requests

Four purposes in XTS revision `6cf94400` report **TET FAIL** with X.Org libXt 1.3.1. Both public calls use `_XtMakeGeometryRequest` in `src/Geometry.c`. Its checks for an invalid parent and a missing geometry manager are compiled out for compatibility with existing Xaw and Motif applications. With no geometry manager, libXt handles the request as it would for an unmanaged widget. [X.Org libXt 1.3.1 source archive](https://www.x.org/releases/individual/lib/libXt-1.3.1.tar.xz)

| Xt8 program | Purpose | Error expected by XTS | Fixture |
| --- | --- | --- | --- |
| `XtMakeGeometryRequest` | 3 | `invalidParent` | An unmanaged Core child requests new geometry from an unrealized Core parent. |
| `XtMakeGeometryRequest` | 4 | `invalidGeometryManager` | A managed Label submits an empty geometry request to a realized AvsForm3 whose geometry manager is NULL. |
| `XtMakeResizeRequest` | 3 | `invalidParent` | An unmanaged Core child requests a new size from an unrealized Core parent. |
| `XtMakeResizeRequest` | 4 | `invalidGeometryManager` | A managed Label requests a 10-by-10 size from a realized AvsForm3 whose geometry manager is NULL. |

Both TP3 fixtures also meet the rule that an unmanaged widget or a widget with an unrealized parent receives `XtGeometryYes`. Chapter 6 lists this rule alongside the invalid-parent error rule. [Xt Intrinsics, Geometry Management](https://www.x.org/releases/current/doc/libXt/intrinsics.html#XtMakeGeometryRequest)

The Xt8 input patches initialize the requests in TP3. The resize fixtures read the widget's actual dimensions with `XtVaGetValues`. This lets TP6 request the current size and test the unchanged-size result. The original AVS widget copied uninitialized proposed dimensions from `XtQueryGeometry`, which could turn the test into a zero-width resize. [XTS input corrections](../../tools/xts-inputs/Xt8)
