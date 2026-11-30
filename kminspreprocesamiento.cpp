#include "iostream"
#include "climits"
#include "vector"

using namespace std;

struct Punto
{
	float x, y;
};

float randomfloat() {
	return (float)(rand()) / (float)(rand());

}

struct resultadokmeans
{
	vector<int> etiquetas;
	vector<Punto> centroides;
	float inercia; //suma de distancias^2 a su centroide
	int iteraciones;
};


vector<Punto> generarpunto(int N) {
	vector<Punto> devolver(N);
	for (int i = 0; i < N; i++)
	{
		devolver[i].x = randomfloat();
		devolver[i].y = randomfloat();
	}
	return devolver;

}

float distancia(Punto& a, Punto& b) {
	float dx = a.x - b.x;
	float dy = a.y - b.y;

	return sqrt(dx * dx + dy * dy);


}

int centroidemascercano(Punto& p, vector<Punto>& cents) {

	int mejor = 0;
	float dist_min = numeric_limits<float>::max();
	for (size_t i = 0; i < (int)cents.size(); i++)
	{
		float d = distancia(p, cents[i]);
		if (d < dist_min)
		{
			dist_min = d;
			mejor = (int)i;
		}

	}
	return mejor;
}



resultadokmeans kmeans(vector<Punto>& vec, int k, int maximodeiteraciones = 100) {
	int n = (int)vec.size();
	resultadokmeans resul;
	resul.etiquetas.assign(n, -1);
	resul.inercia = 0;
	resul.iteraciones = 0;

	if (k <= 0 || n == 0)
	{
		return resul;
	}
	if (k > n)
	{
		k = n;
	}

	vector<bool> usado(n, false);
	while ((int)resul.centroides.size() < k)
	{
		int idx = rand() % n;
		if (!usado[idx])
		{
			usado[idx] = true;
			resul.centroides.push_back(vec[idx]);
		}
	}

	bool cambio = true;
	while (cambio && resul.iteraciones < maximodeiteraciones)
	{
		cambio = false;
		resul.iteraciones++;


		//asignacion de punto a centroides
		for (int i = 0; i < n; i++)
		{
			int c = centroidemascercano(vec[i], resul.centroides);
			if (c != resul.etiquetas[i])
			{
				resul.etiquetas[i] = c; //asignamos centroide
				cambio = true;
			}
		}

		vector<Punto> suma(k, { 0,0 });
		vector<int> cuenta(k, 0);

		for (int i = 0; i < n; i++)
		{
			suma[resul.etiquetas[i]].x = suma[resul.etiquetas[i]].x + vec[i].x;
			suma[resul.etiquetas[i]].y = suma[resul.etiquetas[i]].y + vec[i].y;
			cuenta[resul.etiquetas[i]]++;
		}

		for (int i = 0; i < k; i++)
		{
			if (cuenta[i] > 0)
			{
				resul.centroides[i].x = suma[i].x / cuenta[i];
				resul.centroides[i].y = suma[i].y / cuenta[i];
			}
			else
			{
				resul.centroides[i] = vec[rand() % n];
				cambio = true;
			}
		}


	}

	for (int i = 0; i < n; i++)
	{
		float d = distancia(vec[i], resul.centroides[resul.etiquetas[i]]);
		resul.inercia =  resul.inercia + d * d;
	}

	return resul;
}

int mejorK_metodocodo(vector<Punto>& puntos, int kmax, int reinicios = 10) {

	vector<float> inercias(kmax + 1, 0);
	for (int i = 1; i <= kmax; i++)
	{
		float mejor = numeric_limits<float>::max();
		for (int j = 0; j < reinicios; j++)
		{
			float in = kmeans(puntos, i).inercia;
			if (in < mejor)
			{
				mejor = in;

			}
		}
		inercias[i] = mejor;

	}

	float i1 = inercias[1];
	float iN = inercias[kmax];

	int mejorK = 1;
	float maxDist = -1;

	for (int i = 1; i <= kmax; i++)
	{
		float x = (float)(i - 1) / (kmax - 1);
		float y = (inercias[i] - iN) / (i1 - iN);

		float d = fabs(x + y - 1.0f);
		if (d > maxDist)
		{
			maxDist = d;
			mejorK = i;
		}
	}

	return mejorK;
}


void imprimirKMeans(vector<Punto>& pts, resultadokmeans& r)
{
	for (size_t i = 0; i < pts.size(); i++) {
		cout << "Punto " << i << " (" << pts[i].x << ", " << pts[i].y << ")"
			<< " -> cluster " << r.etiquetas[i] << "\n";
	}
}

int main() {

	srand((unsigned)time(nullptr));
	int kmax = 8;
	vector<Punto> generar = generarpunto(60);

	int K = mejorK_metodocodo(generar, kmax);
	cout << "mejor K: " << K << endl;

	resultadokmeans r = kmeans(generar, K);
	imprimirKMeans(generar, r);




	return 0;


}
