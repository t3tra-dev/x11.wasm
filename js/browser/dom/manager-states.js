// @ts-check
/* State controls, saved normal geometry, and an explicit offscreen recovery path. */
(function attachX11WasmManagerStates(global) {
  "use strict";
  const { X11WasmDOMBackend, CW_X, CW_Y, CW_WIDTH, CW_HEIGHT } = global["X11WasmDOMPrivate"];
  const TITLE_HEIGHT = 28;
  const TASKBAR_HEIGHT = 32;
  const GEOMETRY_MASK = CW_X | CW_Y | CW_WIDTH | CW_HEIGHT;

  Object.assign(X11WasmDOMBackend.prototype, /** @type {any} */ ({
    /** @param {number} id @param {number} state @param {number} time */
    setWindowManagerState(id, state, time) {
      const setState = this.module?.["_X11WasmManagerSetWindowState"];
      if (this.managerGesture || this.windowManagerActionsBlocked() || typeof setState !== "function") return 0;
      const result = setState(id, state, Math.max(0, Math.floor(time)));
      if (result) this.flush();
      return result;
    },

    /** @param {number} id @param {string} action @param {number} time */
    windowManagerDecorationAction(id, action, time) {
      let result = 0;
      if (action === "close") result = this.closeWindowManagerFrame(id, time);
      else if (action === "minimize") result = this.setWindowManagerState(id, 1, time);
      else if (action === "maximize") result = this.toggleWindowManagerMaximize(id, time);
      else if (action === "restore") result = this.restoreWindowManagerFrame(id, time);
      if (["close", "minimize", "maximize", "restore"].includes(action)) {
        this.restoreFocusedInput({ suppressFocusEvent: true });
      }
      return result;
    },

    /** @param {X11WasmDOMResource} resource @param {X11WasmDOMResource} metadata
     * @returns {{ x: number, y: number, width: number, height: number } | null} */
    windowManagerMaximizeGeometry(resource, metadata) {
      const root = this.screenRootFor(resource.id);
      if (!root) return null;
      const width = root.width - resource.borderWidth * 2;
      const height = root.height - TITLE_HEIGHT - TASKBAR_HEIGHT - resource.borderWidth * 2;
      if (width < 1 || height < 1) return null;
      const size = this.constrainWindowManagerSize(metadata, width, height, width, height);
      if (!size) return null;
      return { x: 0, y: TITLE_HEIGHT, width: size.width, height: size.height };
    },

    /** @param {number} id @param {number} time */
    toggleWindowManagerMaximize(id, time) {
      const resource = this.resources.get(id);
      const frame = this.managerFrames.get(id);
      const metadata = frame && this.resources.get(frame.identity.metadataId);
      if (!resource || !metadata || metadata.fullscreen || resource.fullscreen ||
          this.managerGesture || this.windowManagerActionsBlocked() ||
          typeof this.module?.["_X11WasmManagerSetWindowState"] !== "function") return 0;
      const previous = { x: resource.x, y: resource.y, width: resource.width, height: resource.height };
      const zoomed = metadata.zoomed || resource.zoomed;
      const next = zoomed ? this.managerRestoreGeometries.get(id) || previous
        : this.windowManagerMaximizeGeometry(resource, metadata);
      if (!next) return 0;
      const changed = Object.keys(previous).some((key) => previous[key] !== next[key]);
      this.managerStateChanging = id;
      try {
        if (changed && !this.configureWindowManager(id, next.x, next.y, next.width, next.height, GEOMETRY_MASK)) return 0;
        const result = this.setWindowManagerState(id, zoomed ? 0 : 2, time);
        if (!result) {
          if (changed) this.configureWindowManager(id, previous.x, previous.y, previous.width, previous.height, GEOMETRY_MASK);
          return 0;
        }
        if (zoomed) this.managerRestoreGeometries.delete(id);
        else this.managerRestoreGeometries.set(id, previous);
        return result;
      } finally {
        this.managerStateChanging = 0;
      }
    },

    /** @param {X11WasmDOMResource} resource @param {X11WasmDOMManagerFrame} frame
     * @param {X11WasmDOMResource} metadata */
    syncWindowManagerStateGeometry(resource, frame, metadata) {
      const zoomed = metadata.zoomed || resource.zoomed;
      const root = this.screenRootFor(resource.id);
      if (!root) return;
      const bounds = `${root.width},${root.height}`;
      const previousZoomed = frame.lastZoomed;
      const fullscreen = this.windowFillsScreen(metadata) || this.windowFillsScreen(resource);
      const resized = frame.lastBounds !== bounds || (frame.lastFullscreen && !fullscreen);
      const geometry = [resource.x, resource.y, resource.width, resource.height].join(",");
      if (zoomed && previousZoomed === true && frame.lastGeometry && frame.lastGeometry !== geometry &&
          this.managerConfiguring !== resource.id && this.managerStateChanging !== resource.id &&
          !fullscreen && !frame.lastFullscreen && !resource.managerFullscreenGeometry) {
        this.managerRestoreGeometries.set(resource.id,
          { x: resource.x, y: resource.y, width: resource.width, height: resource.height });
      }
      if (metadata.wmState === "iconic" || this.managerStateChanging === resource.id) return;
      let next;
      if (fullscreen) {
        // Fullscreen is temporary geometry, not a new pre-zoom restore target.
        resource.managerFullscreenGeometry ||= {
          x: resource.x, y: resource.y, width: resource.width, height: resource.height,
          zoomed, metadataId: metadata.id,
        };
        next = this.windowStateFillGeometry(resource);
      } else if (resource.managerFullscreenGeometry) {
        const saved = resource.managerFullscreenGeometry;
        next = zoomed ? this.windowManagerMaximizeGeometry(resource, metadata)
          : (saved.zoomed ? this.managerRestoreGeometries.get(resource.id) : null) || saved;
      } else if (zoomed && (previousZoomed !== true || resized)) {
        if (previousZoomed === false && !this.managerRestoreGeometries.has(resource.id)) {
          this.managerRestoreGeometries.set(resource.id,
            { x: resource.x, y: resource.y, width: resource.width, height: resource.height });
        }
        next = this.windowManagerMaximizeGeometry(resource, metadata);
      } else if (!zoomed && previousZoomed === true) {
        next = this.managerRestoreGeometries.get(resource.id);
      }
      if (next) {
        const changed = resource.x !== next.x || resource.y !== next.y ||
          resource.width !== next.width || resource.height !== next.height;
        if (changed) {
          if (fullscreen || resource.managerFullscreenGeometry) {
            // Viewport geometry must not be restricted by normal WM size hints.
            const configure = this.module?.["_X11WasmConfigureWindow"];
            if (this.windowManagerActionsBlocked() || typeof configure !== "function") return;
            const previous = this.managerConfiguring;
            this.managerConfiguring = resource.id;
            try {
              if (!configure(resource.id, next.x, next.y, next.width, next.height, GEOMETRY_MASK)) return;
              this.flush();
            } finally {
              this.managerConfiguring = previous;
            }
          } else if (!this.configureWindowManager(resource.id, next.x, next.y, next.width, next.height, GEOMETRY_MASK)) {
            return;
          }
          if (this.resources.get(resource.id) !== resource || this.managerFrames.get(resource.id) !== frame) return;
        }
        if (!fullscreen) {
          if (resource.managerFullscreenGeometry) {
            resource.managerFullscreenGeometry = undefined;
            resource.normalGeometry = undefined;
            metadata.normalGeometry = undefined;
          }
          if (!zoomed) this.managerRestoreGeometries.delete(resource.id);
        }
      } else if (zoomed && (previousZoomed !== true || resized)) {
        return;
      }
      frame.lastGeometry = [resource.x, resource.y, resource.width, resource.height].join(",");
      frame.lastZoomed = zoomed;
      frame.lastBounds = bounds;
      frame.lastFullscreen = fullscreen;
    },

    /** @param {number} id @param {number} time */
    restoreWindowManagerFrame(id, time) {
      const resource = this.resources.get(id);
      const frame = this.managerFrames.get(id);
      const metadata = frame && this.resources.get(frame.identity.metadataId);
      if (!resource || !metadata || this.managerGesture || this.windowManagerActionsBlocked()) return 0;
      if (metadata.wmState === "iconic" &&
          !this.setWindowManagerState(id, metadata.zoomed || resource.zoomed ? 2 : 0, time)) return 0;
      if (!(metadata.zoomed || resource.zoomed || metadata.fullscreen || resource.fullscreen)) {
        const root = this.screenRootFor(resource.id);
        const outerWidth = resource.width + resource.borderWidth * 2;
        const x = outerWidth > root.width ? root.width - outerWidth
          : Math.max(0, Math.min(resource.x, root.width - outerWidth));
        const y = Math.max(TITLE_HEIGHT,
          Math.min(resource.y, Math.max(TITLE_HEIGHT, root.height - TASKBAR_HEIGHT)));
        if ((x !== resource.x || y !== resource.y) &&
            !this.configureWindowManager(id, x, y, resource.width, resource.height, CW_X | CW_Y)) return 0;
      }
      return this.activateWindowManagerFrame(id, time);
    },

    syncWindowManagerTaskbar() {
      if (!this.rootElement || !this.document) return;
      const active = new Set();
      for (const [id, frame] of this.managerFrames) {
        const resource = this.resources.get(id);
        const metadata = this.resources.get(frame.identity.metadataId);
        if (!resource || !metadata || metadata.wmState === "withdrawn" ||
            (!resource.mapped && metadata.wmState !== "iconic")) continue;
        active.add(id);
        const root = this.screenRootFor(id);
        if (!root?.element) continue;
        let taskbar = this.managerTaskbars.get(root.id);
        if (!taskbar) {
          taskbar = this.document.createElement("div");
          taskbar.className = "x11-wasm-taskbar";
          taskbar.setAttribute("data-x11-wasm-taskbar", "");
          taskbar.setAttribute("data-x11-wasm-decoration", "taskbar");
          taskbar.setAttribute("role", "toolbar");
          taskbar.setAttribute("aria-label", "Windows");
          root.element.append(taskbar);
          this.managerTaskbars.set(root.id, taskbar);
          if (root.id === this.rootWindow) this.managerTaskbar = taskbar;
        }
        let button = this.managerTasks.get(id);
        if (!button) {
          button = this.document.createElement("button");
          button.type = "button";
          button.className = "x11-wasm-task";
          button.setAttribute("data-x11-wasm-task", String(id));
          button.setAttribute("data-x11-wasm-decoration", "restore");
          taskbar.append(button);
          this.managerTasks.set(id, button);
        }
        const title = metadata.title || "Untitled";
        if (button.textContent !== title) button.textContent = title;
        const iconic = metadata.wmState === "iconic";
        const label = `${iconic ? "Restore" : "Show"} ${title}`;
        if (button.title !== label) button.title = label;
        if (button.getAttribute("aria-label") !== label) button.setAttribute("aria-label", label);
        if (button.getAttribute("aria-pressed") !== String(!iconic &&
            frame.element.getAttribute("data-x11-wasm-active") === "1")) {
          button.setAttribute("aria-pressed", String(!iconic && frame.element.getAttribute("data-x11-wasm-active") === "1"));
        }
        button.disabled = this.windowManagerActionsBlocked() ||
          (iconic && typeof this.module?.["_X11WasmManagerSetWindowState"] !== "function");
      }
      for (const [id, button] of this.managerTasks) {
        if (!active.has(id)) { button.remove(); this.managerTasks.delete(id); }
      }
      for (const [id, taskbar] of this.managerTaskbars) {
        if (!taskbar.childElementCount) {
          taskbar.remove();
          this.managerTaskbars.delete(id);
          if (id === this.rootWindow) this.managerTaskbar = null;
        }
      }
    },

    removeWindowManagerTaskbar() {
      for (const taskbar of this.managerTaskbars.values()) taskbar.remove();
      this.managerTaskbars.clear();
      this.managerTaskbar = null;
      this.managerTasks.clear();
    },
  }));
})(typeof globalThis !== "undefined" ? globalThis : window);
