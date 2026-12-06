#include "XlibInt.h"

Region
XPolygonRegion(
    XPoint *points,
    int npoints,
    int fillRule)
{
    Region region = XCreateRegion();
    X11WasmRegion *regionPtr = (X11WasmRegion *)region;
    BrowserPolygonIntersection *intersections;
    XRectangle *rects = NULL;
    int rectCount = 0;
    int minY, maxY;
    int i, y;

    if ((points == NULL) || (npoints < 3)
	    || (fillRule < EvenOddRule) || (fillRule > WindingRule)) {
	return region;
    }
    minY = maxY = points[0].y;
    for (i = 1; i < npoints; i++) {
	if (points[i].y < minY) {
	    minY = points[i].y;
	}
	if (points[i].y > maxY) {
	    maxY = points[i].y;
	}
    }
    if (minY == maxY) {
	return region;
    }
    intersections = (BrowserPolygonIntersection *)ckalloc(
	    sizeof(BrowserPolygonIntersection) * (size_t)npoints);
    for (y = minY; y < maxY; y++) {
	int intersectionCount = 0;

	for (i = 0; i < npoints; i++) {
	    XPoint *aPtr = &points[i];
	    XPoint *bPtr = &points[(i + 1) % npoints];
	    int winding = (bPtr->y > aPtr->y) ? 1 : -1;
	    const XPoint *top = winding > 0 ? aPtr : bPtr;
	    const XPoint *bottom = winding > 0 ? bPtr : aPtr;
	    int height = bottom->y - top->y;
	    long long numerator;

	    if (y < top->y || y >= bottom->y) {
		continue;
	    }
	    /* X11 samples integer coordinates and excludes the right edge.
	     * Round the intersection up exactly, including for negative slopes. */
	    numerator = (long long)(y - top->y) * (bottom->x - top->x);
	    intersections[intersectionCount].x = top->x + (int)(numerator / height)
		    + (numerator % height > 0);
	    intersections[intersectionCount].winding = winding;
	    intersectionCount++;
	}
	if (intersectionCount < 2) {
	    continue;
	}
	BrowserSortPolygonIntersections(intersections, intersectionCount);
	if (fillRule == EvenOddRule) {
	    for (i = 0; i + 1 < intersectionCount; i += 2) {
		BrowserAppendPolygonSpan(&rects, &rectCount,
			intersections[i].x, intersections[i + 1].x, y);
	    }
	} else {
	    int winding = 0;
	    int spanStart = 0;

	    for (i = 0; i < intersectionCount; i++) {
		int oldWinding = winding;

		winding += intersections[i].winding;
		if ((oldWinding == 0) && (winding != 0)) {
		    spanStart = intersections[i].x;
		} else if ((oldWinding != 0) && (winding == 0)) {
		    BrowserAppendPolygonSpan(&rects, &rectCount, spanStart,
			    intersections[i].x, y);
		}
	    }
	}
    }
    ckfree(intersections);
    BrowserRegionSetRectangles(regionPtr, rects, rectCount);
    if (rects != NULL) {
	ckfree(rects);
    }
    return region;
}
