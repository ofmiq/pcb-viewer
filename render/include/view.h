#ifndef PCB_VIEW_H
#define PCB_VIEW_H

/**
 * @file view.h
 * @brief Viewport transform, navigation and coordinate conversion.
 * @ingroup render
 */

/** @brief Scale and translation defining the current viewport. */
typedef struct {
  double scale;
  double tx;
  double ty;
} PcbView;

/** @brief Fit the world rectangle into the viewport. 
 * @param[in,out] v View state to update or query.
 * @param[in] world_w World-space width.
 * @param[in] world_h World-space height.
 * @param[in] width Receives or specifies the image width in pixels.
 * @param[in] height Receives or specifies the image height in pixels.
 * @return None.
 */
void view_fit(PcbView* v, double world_w, double world_h, int width, int height);

/** @brief Zoom around a fixed screen-space point. 
 * @param[in,out] v View state to update or query.
 * @param[in] screen_x Screen-space X coordinate.
 * @param[in] screen_y Screen-space Y coordinate.
 * @param[in] factor Zoom factor.
 * @return None.
 */
void view_zoom_at(PcbView* v, double screen_x, double screen_y, double factor);

/** @brief Pan the viewport by a screen-space offset. 
 * @param[in,out] v View state to update or query.
 * @param[in] dx Horizontal movement in screen coordinates.
 * @param[in] dy Vertical movement in screen coordinates.
 * @return None.
 */
void view_pan(PcbView* v, double dx, double dy);

/** @brief Constrain the viewport to the world bounds. 
 * @param[in,out] v View state to update or query.
 * @param[in] world_w World-space width.
 * @param[in] world_h World-space height.
 * @param[in] width Receives or specifies the image width in pixels.
 * @param[in] height Receives or specifies the image height in pixels.
 * @return None.
 */
void view_clamp(PcbView* v, double world_w, double world_h, int width, int height);

/** @brief Check whether a world-space rectangle intersects the viewport. 
 * @param[in] v View state to update or query.
 * @param[in] width Receives or specifies the image width in pixels.
 * @param[in] height Receives or specifies the image height in pixels.
 * @param[in] x0 Left coordinate of the rectangle.
 * @param[in] y0 Top coordinate of the rectangle.
 * @param[in] x1 Right coordinate of the rectangle.
 * @param[in] y1 Bottom coordinate of the rectangle.
 * @return Operation status or computed integer value.
 */
int view_sees_rect(const PcbView* v, int width, int height, double x0, double y0, double x1,
                   double y1);

/** @brief Convert screen coordinates to world coordinates. 
 * @param[in] v View state to update or query.
 * @param[in] sx Screen-space X coordinate.
 * @param[in] sy Screen-space Y coordinate.
 * @param[out] wx Receives the world-space X coordinate.
 * @param[out] wy Receives the world-space Y coordinate.
 * @return None.
 */
void view_screen_to_world(const PcbView* v, double sx, double sy, double* wx, double* wy);

/** @brief Convert world coordinates to screen coordinates. 
 * @param[in] v View state to update or query.
 * @param[in] wx Receives the world-space X coordinate.
 * @param[in] wy Receives the world-space Y coordinate.
 * @param[out] sx Screen-space X coordinate.
 * @param[out] sy Screen-space Y coordinate.
 * @return None.
 */
void view_world_to_screen(const PcbView* v, double wx, double wy, double* sx, double* sy);

#endif
