import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

from sklearn.datasets import load_iris, load_wine, make_classification
from sklearn.preprocessing import StandardScaler
from sklearn.metrics import accuracy_score

from qiskit import QuantumCircuit
from qiskit.quantum_info import SparsePauliOp, Statevector

# config params
DATASET      = "wine" # "iris" | "wine" | "synthetic"
N_SYNTHETIC  = 1000 # only used when DATASET="synthetic";
EVAL_EVERY   = 1

SMOOTH_WIN   = 10

NUM_CLASSES  = 3
NUM_FEATURES = 4 # amplitude embedding needs exactly 4 (= 2^NUM_QUBITS)
NUM_QUBITS   = int(np.ceil(np.log2(NUM_FEATURES)))  # 2
NUM_LAYERS   = 6
MARGIN       = 0.15
BATCH_SIZE   = 10
LR           = 0.01
TOTAL_ITERS  = 80
TRAIN_SPLIT  = 0.75
RANDOM_STATE = 42

np.random.seed(RANDOM_STATE)

OBSERVABLE = SparsePauliOp("IZ")   # <Z> on qubit-0 in 2-qubit register

# Dataset loading
def load_dataset(name: str):
    """
    iris: 150 samples, 4 features, 3 classes
    wine: 178 samples, 13 features, 3 classes
    synthetic: N_SYNTHETIC samples, 4 features, 3 classes (sklearn generator)
    """
    if name == "iris":
        ds = load_iris()
        X, y = ds.data.astype(float), ds.target

    elif name == "wine":
        from sklearn.decomposition import PCA
        ds = load_wine()
        X_raw = StandardScaler().fit_transform(ds.data.astype(float))
        X = PCA(n_components=NUM_FEATURES, random_state=RANDOM_STATE).fit_transform(X_raw)
        y = ds.target

    elif name == "synthetic":
        # make_classification gives you full control over the problem
        X, y = make_classification(
            n_samples     = N_SYNTHETIC,
            n_features    = NUM_FEATURES,
            n_informative = 3,       # how many features actually matter
            n_redundant   = 1,       # linear combos of informative features
            n_classes     = NUM_CLASSES,
            n_clusters_per_class = 1,
            class_sep     = 1.2,     # higher = easier problem; lower = harder
            random_state  = RANDOM_STATE,
        )
        X = X.astype(float)

    else:
        raise ValueError(f"Unknown dataset: {name!r}. Choose iris | wine | synthetic")

    norms = np.linalg.norm(X, axis=1, keepdims=True)
    norms = np.where(norms < 1e-10, 1.0, norms)
    return X / norms, y.astype(float)


X_all, y_all = load_dataset(DATASET)

idx     = np.random.permutation(len(y_all))
n_train = int(TRAIN_SPLIT * len(y_all))
X_train, y_train = X_all[idx[:n_train]], y_all[idx[:n_train]]
X_test,  y_test  = X_all[idx[n_train:]], y_all[idx[n_train:]]

print(f"Dataset          : {DATASET}  ({len(y_all)} samples)")
print(f"Training samples : {len(y_train)}")
print(f"Test samples     : {len(y_test)}")
print(f"Accuracy eval    : every {EVAL_EVERY} iterations\n")


# Circuit construction
def amplitude_embed(qc, features):
    padded = np.zeros(2 ** NUM_QUBITS, dtype=complex)
    padded[:len(features)] = features
    norm = np.linalg.norm(padded)
    if norm > 1e-10:
        padded /= norm
    qc.initialize(padded, range(NUM_QUBITS))

def variational_layer(qc, params, layer_idx):
    base = layer_idx * NUM_QUBITS * 3
    for q in range(NUM_QUBITS):
        a = params[base + q*3+0]
        b = params[base + q*3+1]
        g = params[base + q*3+2]
        qc.rz(a, q); qc.ry(b, q); qc.rz(g, q)
    for q in range(NUM_QUBITS - 1):
        qc.cx(q, q+1)
    if NUM_QUBITS >= 2:
        qc.cx(NUM_QUBITS - 1, 0)

def build_circuit(features, params):
    qc = QuantumCircuit(NUM_QUBITS)
    amplitude_embed(qc, features)
    for l in range(NUM_LAYERS):
        variational_layer(qc, params, l)
    return qc

def expectation_value(features, params):
    sv = Statevector(build_circuit(features, params))
    return float(sv.expectation_value(OBSERVABLE).real)

def param_shift_grad(features, params):
    grad = np.zeros_like(params)
    shift = np.pi / 2.0
    for i in range(len(params)):
        p_p = params.copy(); p_p[i] += shift
        p_m = params.copy(); p_m[i] -= shift
        grad[i] = (expectation_value(features, p_p) -
                   expectation_value(features, p_m)) / 2.0
    return grad

def margin_loss_and_grads(batch_X, batch_y, all_weights, all_biases):
    n  = len(batch_y)
    P  = len(all_weights[0])
    dW = [np.zeros(P) for _ in range(NUM_CLASSES)]
    db = [0.0          for _ in range(NUM_CLASSES)]
    total_loss = 0.0

    for x, y_true in zip(batch_X, batch_y):
        y_true = int(y_true)
        scores_val = [expectation_value(x, all_weights[c]) + all_biases[c] for c in range(NUM_CLASSES)]
        s_true = scores_val[y_true]

        violators = []
        for j in range(NUM_CLASSES):
            if j == y_true:
                continue
            mv = scores_val[j] - s_true + MARGIN
            if mv > 0:
                total_loss += mv
                violators.append(j)

        if violators:
            g_true = param_shift_grad(x, all_weights[y_true])
            dW[y_true] -= g_true * len(violators)
            db[y_true] -= len(violators)
            for j in violators:
                dW[j] += param_shift_grad(x, all_weights[j])
                db[j] += 1.0

    return total_loss/n, [g/n for g in dW], [b/n for b in db]

def classify(X_data, all_weights, all_biases):
    return np.array([
        int(np.argmax([expectation_value(x, all_weights[c]) + all_biases[c] for c in range(NUM_CLASSES)]))
        for x in X_data
    ])


# Parameters and Adam state
P = NUM_LAYERS * NUM_QUBITS * 3 # 36 per circuit

all_weights = [0.1 * np.random.randn(P) for _ in range(NUM_CLASSES)]
all_biases  = [0.1                      for _ in range(NUM_CLASSES)]

print(f"Params per classifier : {P} weights + 1 bias = {P+1}")
print(f"Total parameters      : {NUM_CLASSES*(P+1)}\n")

m_w = [np.zeros(P) for _ in range(NUM_CLASSES)]
v_w = [np.zeros(P) for _ in range(NUM_CLASSES)]
m_b = [0.0 for _ in range(NUM_CLASSES)]
v_b = [0.0 for _ in range(NUM_CLASSES)]
BETA1, BETA2, EPS = 0.9, 0.999, 1e-8


# Training loop
cost_history                = []
eval_iters, train_acc_hist, test_acc_hist = [], [], []

for it in range(1, TOTAL_ITERS + 1):
    idx_batch = np.random.randint(0, len(y_train), BATCH_SIZE)
    loss, dW, db = margin_loss_and_grads(
        X_train[idx_batch], y_train[idx_batch], all_weights, all_biases
    )

    for c in range(NUM_CLASSES):
        m_w[c] = BETA1*m_w[c] + (1-BETA1)*dW[c]
        v_w[c] = BETA2*v_w[c] + (1-BETA2)*dW[c]**2
        m_b[c] = BETA1*m_b[c] + (1-BETA1)*db[c]
        v_b[c] = BETA2*v_b[c] + (1-BETA2)*db[c]**2

        mw_hat = m_w[c]/(1-BETA1**it); vw_hat = v_w[c]/(1-BETA2**it)
        mb_hat = m_b[c]/(1-BETA1**it); vb_hat = v_b[c]/(1-BETA2**it)

        all_weights[c] -= LR * mw_hat / (np.sqrt(vw_hat) + EPS)
        all_biases[c]  -= LR * mb_hat / (np.sqrt(vb_hat) + EPS)

    cost_history.append(loss)

    if it % EVAL_EVERY == 0 or it == 1:
        train_acc = accuracy_score(
            y_train.astype(int), classify(X_train, all_weights, all_biases)
        )
        test_acc = accuracy_score(
            y_test.astype(int), classify(X_test, all_weights, all_biases)
        )
        eval_iters.append(it)
        train_acc_hist.append(train_acc)
        test_acc_hist.append(test_acc)

        print(f"Iter: {it:5d} | Cost: {loss:.7f} | "
              f"Acc train: {train_acc:.4f} | Acc test: {test_acc:.4f}")
    else:
        print(f"Iter: {it:5d} | Cost: {loss:.7f}")


print("\n" + "="*50)
print(f"Final train accuracy : {train_acc_hist[-1]:.4f}")
print(f"Final test  accuracy : {test_acc_hist[-1]:.4f}")
print("="*50)

# Plot
def rolling_avg(arr, win):
    if win <= 1 or len(arr) < win:
        return np.array(arr)
    kernel = np.ones(win) / win
    padded = np.pad(arr, win//2, mode="edge")
    return np.convolve(padded, kernel, mode="valid")[:len(arr)]

iters_all  = np.arange(1, TOTAL_ITERS + 1)
eval_iters = np.array(eval_iters)
tr_smooth  = rolling_avg(train_acc_hist, SMOOTH_WIN)
te_smooth  = rolling_avg(test_acc_hist,  SMOOTH_WIN)

fig, ax1 = plt.subplots(figsize=(11, 5))

#cost
ax1.set_xlabel("Iteration", fontsize=14)
ax1.set_ylabel("Margin Loss", fontsize=14, color="tab:red")
ax1.plot(iters_all, cost_history,
         color="tab:red",
         linewidth=1.5,
         alpha=0.4,
         label="Loss (raw)"
         )
ax1.plot(iters_all, rolling_avg(cost_history, SMOOTH_WIN),
         color="tab:red",
         linewidth=2.5,
         label=f"Loss (avg {SMOOTH_WIN})"
         )
ax1.tick_params(axis="y", labelcolor="tab:red")

#accuracy
ax2 = ax1.twinx()
ax2.set_ylabel("Accuracy", fontsize=14)
ax2.plot(eval_iters, train_acc_hist,
         color="tab:blue",
         linewidth=1,
         linestyle="--",
         alpha=0.35,
         label="_nolegend_"
         )
ax2.plot(eval_iters, tr_smooth,
         color="tab:blue",
         linewidth=2.5,
         linestyle="--",
         label=f"Train Acc (avg {SMOOTH_WIN})"
         )
ax2.plot(eval_iters, test_acc_hist,
         color="tab:green",
         linewidth=1,
         alpha=0.35,
         label="_nolegend_"
         )
ax2.plot(eval_iters, te_smooth,
         color="tab:green",
         linewidth=2.5,
         label=f"Test Acc (avg {SMOOTH_WIN})"
         )
ax2.set_ylim(0, 1.05)

lines1, labels1 = ax1.get_legend_handles_labels()
lines2, labels2 = ax2.get_legend_handles_labels()
ax2.legend(lines1+lines2, labels1+labels2, loc="lower right", fontsize=11)

plt.title(
    f"Qiskit Multiclass Margin Classifier -- {DATASET.capitalize()} Dataset",
    fontsize=15
)
plt.tight_layout()
plt.savefig(f"training_curves_{DATASET.capitalize()}.png", dpi=150)