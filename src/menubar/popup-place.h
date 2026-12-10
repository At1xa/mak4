/* Requires CoreGraphics/CGGeometry.h; objc/runtime.h for mak4_popup_content.
 */
struct PopupMargin {
	double top, left, bottom, right;
};

static inline double
popup_edge_top(double edge, int toppanel, double height, double margin)
{
	return toppanel ? edge + margin : edge + height - margin;
}

CGPoint popup_place(CGRect slot, double edge, CGRect screen, CGSize size,
                    struct PopupMargin margin, double spacing);
#ifdef _OBJC_RUNTIME_H
struct PopupMargin mak4_popup_content(id window, int *ready);
#endif
