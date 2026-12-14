// Ahead of everything else on purpose: see the module.
import './earlyGlobals'
import 'nitro-ui-runtime'
import { createElement } from 'react'
import { Application, renderRoot, ViewController, Window } from 'nitro-ui-renderer'
import { App } from './App'

Application.registerRoot((scene) => {
  const controller = new ViewController()
  const window = new Window(scene, controller)
  renderRoot(createElement(App), controller)
  return window
})
