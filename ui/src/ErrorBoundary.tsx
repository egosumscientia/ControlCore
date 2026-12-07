import { Component, type ErrorInfo, type ReactNode } from "react";

type Props = { children: ReactNode };

type State = { error: Error | null };

export class ErrorBoundary extends Component<Props, State> {
  state: State = { error: null };

  static getDerivedStateFromError(error: Error): State {
    return { error };
  }

  componentDidCatch(error: Error, info: ErrorInfo): void {
    console.error("ControlCore UI error", error, info.componentStack);
  }

  render(): ReactNode {
    if (this.state.error) {
      return (
        <main className="login-shell" role="alert">
          <section className="login-card">
            <h1>Interfaz no disponible</h1>
            <p>Se produjo un error de presentación. Recargue para reintentar.</p>
            <p className="muted">{this.state.error.message}</p>
            <button type="button" onClick={() => window.location.reload()}>
              Recargar
            </button>
          </section>
        </main>
      );
    }
    return this.props.children;
  }
}
